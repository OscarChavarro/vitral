import { describe, expect, it } from "vitest";
import { MatrixNxM } from "vsdk/toolkit/mathCore/linealAlgebra/MatrixNxM.js";
import { MatrixSingularException } from "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixSingularException.js";
import { LinearAlgebraEngine } from "vsdk/toolkit/processing/linealAlgebra/LinearAlgebraEngine.js";
import { ComputeStrategy } from "vsdk/toolkit/processing/linealAlgebra/StrategySelector.js";

function matrix2x2(a: number, b: number, c: number, d: number): MatrixNxM {
    return new MatrixNxM(2, 2).withVal(0, 0, a).withVal(0, 1, b).withVal(1, 0, c).withVal(1, 1, d);
}

describe("LinearAlgebraEngineTest", () => {
    describe.each([ComputeStrategy.NAIVE_COFACTOR_CPU, ComputeStrategy.LU_CPU, ComputeStrategy.GAUSS_CPU])(
        "with the strategy %d",
        (strategy) => {
            const engine = LinearAlgebraEngine.fromStrategy(strategy);

            it("inverts a matrix of one element", () => {
                // Action
                const inverse = engine.inverse(new MatrixNxM(1, 1).withVal(0, 0, 4));

                // Assert
                expect(inverse.getVal(0, 0)).toBe(0.25);
            });

            it("gives a null determinant and no inverse to a singular matrix", () => {
                // 1. Arrange
                const singular = matrix2x2(1, 2, 2, 4);

                // Action
                const determinant = engine.determinant(singular);

                // Assert
                expect(determinant).toBeCloseTo(0, 15);
                expect(() => engine.inverse(singular)).toThrow(MatrixSingularException);
            });

            // A small determinant or pivot does not make a matrix singular
            it("inverts diagonals of any scale", () => {
                // 1. Arrange
                const small = matrix2x2(1e-7, 0, 0, 1e-7);
                const mixed = matrix2x2(1e-7, 0, 0, 1e7);

                // Action
                const determinant = engine.determinant(mixed);
                const smallInverse = engine.inverse(small);
                const mixedInverse = engine.inverse(mixed);

                // Assert
                expect(determinant).toBeCloseTo(1, 12);
                expect(smallInverse.getVal(0, 0)).toBeCloseTo(1e7, 6);
                expect(smallInverse.getVal(1, 1)).toBeCloseTo(1e7, 6);
                expect(mixedInverse.getVal(0, 0)).toBeCloseTo(1e7, 6);
                expect(mixedInverse.getVal(1, 1)).toBeCloseTo(1e-7, 17);
            });
        },
    );
});
