import { describe, expect, it } from "vitest";
import { PolynomialAlgorithms } from "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.js";

describe("PolynomialEvaluationTest", () => {
    it("BinomialCoefficientsAreTheTriangleOfPascal", () => {
        const maximumDegree = PolynomialAlgorithms.MAXIMUM_DEGREE;
        for (let total = 0; total <= maximumDegree; total++) {
            expect(PolynomialAlgorithms.getBinomialCoefficient(total, 0)).toBe(1.0);
            expect(PolynomialAlgorithms.getBinomialCoefficient(total, total)).toBe(1.0);
            for (let chosen = 1; chosen < total; chosen++) {
                expect(
                    PolynomialAlgorithms.getBinomialCoefficient(total, chosen),
                    "C(" + total + ", " + chosen + ")",
                ).toBe(
                    PolynomialAlgorithms.getBinomialCoefficient(total - 1, chosen - 1) +
                        PolynomialAlgorithms.getBinomialCoefficient(total - 1, chosen),
                );
            }
        }
    });

    // The evaluation has a version for each number of dimensions up to 15, and a general one
    it("EveryNumberOfDimensionsGivesTheSameValues", () => {
        const degree = 3;
        const parameter = 0.75;
        for (let dimension = 1; dimension <= 40; dimension++) {
            const coefficients = new Float64Array(4 * 40);
            for (let index = 0; index < 4 * dimension; index++) {
                coefficients[index] = ((index * 7 + 3) % 11) - 5;
            }
            const results = new Float64Array(3 * 40);
            PolynomialAlgorithms.evaluatePolynomial(parameter, 2, degree, dimension, coefficients, 0, results, 0);
            const firstResults = new Float64Array(2 * 40);
            PolynomialAlgorithms.evaluatePolynomial(parameter, 1, degree, dimension, coefficients, 0, firstResults, 0);
            const values = new Float64Array(40);
            PolynomialAlgorithms.evaluatePolynomialWithoutDerivatives(
                parameter,
                degree,
                dimension,
                degree * dimension,
                coefficients,
                0,
                values,
                0,
            );
            for (let component = 0; component < dimension; component++) {
                const constantTerm = coefficients[component]!;
                const linearTerm = coefficients[dimension + component]!;
                const quadraticTerm = coefficients[2 * dimension + component]!;
                const cubicTerm = coefficients[3 * dimension + component]!;
                const value =
                    ((cubicTerm * parameter + quadraticTerm) * parameter + linearTerm) * parameter + constantTerm;
                const firstDerivative = (3.0 * cubicTerm * parameter + 2.0 * quadraticTerm) * parameter + linearTerm;
                const secondDerivative = 6.0 * cubicTerm * parameter + 2.0 * quadraticTerm;
                expect(values[component]!).toBe(value);
                expect(firstResults[component]!).toBe(value);
                expect(firstResults[dimension + component]!).toBe(firstDerivative);
                expect(results[component]!).toBe(value);
                expect(results[dimension + component]!).toBe(firstDerivative);
                expect(results[2 * dimension + component]!).toBe(secondDerivative);
            }
        }
    });
});
