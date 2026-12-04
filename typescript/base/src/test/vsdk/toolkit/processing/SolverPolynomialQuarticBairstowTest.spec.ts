import { describe, expect, it } from "vitest";
import { SolverPolynomialQuarticBairstow } from "vsdk/toolkit/processing/SolverPolynomialQuarticBairstow.js";

describe("SolverPolynomialQuarticBairstowTest", () => {
    // Includes the starting points where the method does not converge and has to
    // start again, as x^4 + 2 x^3 - 11 x^2 - 12 x
    it("finds all the small integer roots", () => {
        for (let a = -4; a <= 4; a++) {
            for (let b = a + 1; b <= 4; b++) {
                for (let c = b + 1; c <= 4; c++) {
                    for (let d = c + 1; d <= 4; d++) {
                        // Action
                        const solver = new SolverPolynomialQuarticBairstow(
                            1,
                            -(a + b + c + d),
                            a * b + c * d + (a + b) * (c + d),
                            -((a + b) * c * d + (c + d) * a * b),
                            a * b * c * d,
                        );

                        // Assert
                        const roots = solver.getReal().slice(0, 4);
                        roots.sort((first, second) => first - second);
                        [a, b, c, d].forEach((root, i) => expect(Math.abs(roots[i]! - root)).toBeLessThan(1e-5));
                    }
                }
            }
        }
    });
});
