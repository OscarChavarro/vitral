import { describe, expect, it } from "vitest";
import { BSplineCurveAlgorithms } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.js";
import { NurbsTestDirection } from "../../../environment/geometry/NurbsTestDirection.js";

const DEGREE = 3;
const DIMENSION = 2;
const TOLERANCE = 1e-12;
/** The results must not depend on what the arrays had. */
const INITIAL_RESULT = 100.0;

/** The curve ((1 - t)^3, t^3) in [0, 1], or ((1 - t)^3, 2 t^3) / (1 + t) with its weights. */
class CubicSample {
    private readonly flatKnots = NurbsTestDirection.toArrayOfDoubles([0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0]);
    private readonly poles = Float64Array.of(1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0);
    private readonly weights = Float64Array.of(1.0, 4.0 / 3.0, 5.0 / 3.0, 2.0);
    public readonly results = new Float64Array((DEGREE + 1) * DIMENSION).fill(INITIAL_RESULT);
    public readonly weightResults = new Float64Array(DEGREE + 1).fill(INITIAL_RESULT);

    public evaluate(parameter: number, derivativeRequest: number, extrapolationDegree: number): void {
        const extrapolationModes = Int32Array.of(extrapolationDegree, extrapolationDegree);
        BSplineCurveAlgorithms.evaluate(
            parameter,
            false,
            derivativeRequest,
            extrapolationModes,
            0,
            DEGREE,
            this.flatKnots,
            DIMENSION,
            this.poles,
            0,
            this.results,
            0,
        );
    }

    public evaluateWithWeights(parameter: number, derivativeRequest: number, extrapolationDegree: number): void {
        const extrapolationModes = Int32Array.of(extrapolationDegree, extrapolationDegree);
        BSplineCurveAlgorithms.evaluate(
            parameter,
            false,
            derivativeRequest,
            extrapolationModes,
            0,
            DEGREE,
            this.flatKnots,
            DIMENSION,
            this.poles,
            0,
            this.weights,
            0,
            this.results,
            0,
            this.weightResults,
            0,
        );
    }
}

function expectStart(values: Float64Array, expected: number[]): void {
    for (let index = 0; index < expected.length; index++) {
        expect(Math.abs(values[index]! - expected[index]!), `value ${index}`).toBeLessThanOrEqual(TOLERANCE);
    }
}

describe("BSplineCurveEvaluationTest", () => {
    it("ExtrapolationOfLowerDegreeIsTheTaylorExpansionAtTheEnd", () => {
        const sample = new CubicSample();
        sample.evaluate(1.5, 0, 1);
        expectStart(sample.results, [0.0, 2.5]);
        sample.evaluate(-0.5, 0, 1);
        expectStart(sample.results, [2.5, 0.0]);
        sample.evaluate(1.5, 1, 2);
        expectStart(sample.results, [0.0, 3.25, 0.0, 6.0]);
        sample.evaluate(-0.5, 1, 2);
        expectStart(sample.results, [3.25, 0.0, -6.0, 0.0]);
        sample.evaluate(1.5, 0, DEGREE);
        expectStart(sample.results, [-0.125, 3.375]);
    });

    it("ExtrapolationOfLowerDegreeAlsoExpandsTheWeights", () => {
        const sample = new CubicSample();
        sample.evaluateWithWeights(1.5, 0, 1);
        expectStart(sample.results, [0.0, 5.0]);
        expectStart(sample.weightResults, [2.5]);
        sample.evaluateWithWeights(-0.5, 1, 2);
        expectStart(sample.results, [3.25, 0.0, -6.0, 0.0]);
        expectStart(sample.weightResults, [0.5, 1.0]);
    });

    it("WeightsAreEvaluatedOverAnyInitialContent", () => {
        const sample = new CubicSample();
        sample.evaluateWithWeights(0.5, 2, DEGREE);
        expectStart(sample.results, [0.125, 0.25, -0.75, 1.5, 3.0, 6.0]);
        expectStart(sample.weightResults, [1.5, 1.0, 0.0]);
        expect(sample.weightResults[3]).toBe(INITIAL_RESULT);
    });
});
