import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { RangedArray } from "vsdk/toolkit/common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { AlternateCurveEvaluation } from "vsdk/toolkit/environment/geometry/curve/nurbs/AlternateCurveEvaluation.js";
import type { DifferentiableCurve } from "vsdk/toolkit/environment/geometry/curve/nurbs/DifferentiableCurve.js";
import { NurbsCurve } from "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { BSplineKnotDistribution } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.js";
import { InvalidBSplineException } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { ContinuityOrder } from "vsdk/toolkit/mathCore/numerics/ContinuityOrder.js";
import { NurbsTestDirection } from "../../NurbsTestDirection.js";
import { NurbsTestReference } from "../../NurbsTestReference.js";
import { SampleNurbsCurve } from "../../SampleNurbsCurve.js";

const PI = 3.141592653589793;

function expectNear(expected: Vector3Dd, value: Vector3Dd, what: string, parameter: number): void {
    expect(value.distance(expected), what + " at " + parameter).toBeLessThanOrEqual(1e-10 * (1.0 + expected.length()));
}

/** Circle of radius 1 in four arcs: each one is a parabola in homogeneous coordinates. */
class CircleCurve extends NurbsCurve {
    private static getCirclePoles(): RangedArray<Vector3Dd> {
        const poles = new RangedArray<Vector3Dd>(1, 9);
        for (let index = 1; index <= 9; index++) {
            const angle = ((index - 1) * PI) / 4.0;
            const radius = index % 2 === 0 ? Math.sqrt(2.0) : 1.0;
            poles.setValue(index, new Vector3Dd(radius * Math.cos(angle), radius * Math.sin(angle), 0.0));
        }
        poles.setValue(9, poles.getValue(1));
        return poles;
    }
    private static getCircleWeights(): RangedArrayOfDoubles {
        const weights = new RangedArrayOfDoubles(1, 9);
        for (let index = 1; index <= 9; index++) {
            weights.setValue(index, index % 2 === 0 ? Math.sqrt(0.5) : 1.0);
        }
        return weights;
    }
    public constructor() {
        super(
            CircleCurve.getCirclePoles(),
            CircleCurve.getCircleWeights(),
            NurbsTestDirection.toArrayOfDoubles([0.0, 1.0, 2.0, 3.0, 4.0]),
            NurbsTestDirection.toArrayOfInts([3, 2, 2, 2, 3]),
            2,
        );
    }
}

/** Answers with a fixed value the evaluations whose number of derivatives is the given one, and only these. */
class FixedEvaluation extends AlternateCurveEvaluation {
    private readonly answeredOrder: number;
    public rejectsTheCurve = false;
    public validations = 0;
    public constructor(answeredOrder: number) {
        super();
        this.answeredOrder = answeredOrder;
    }
    public static getFixed(): Vector3Dd {
        return new Vector3Dd(100.0, 200.0, 300.0);
    }
    public override tryEvaluatePoint(parameter: number, result: Vector3Dd[]): boolean {
        result[0] = FixedEvaluation.getFixed();
        return this.answeredOrder === 0;
    }
    public override tryEvaluateUpToFirstDerivative(
        parameter: number,
        result: DifferentiableCurve.ValuesUpToFirstDerivative,
    ): boolean {
        result.setFirstDerivative(FixedEvaluation.getFixed());
        return this.answeredOrder === 1;
    }
    public override tryEvaluateUpToSecondDerivative(
        parameter: number,
        result: DifferentiableCurve.ValuesUpToSecondDerivative,
    ): boolean {
        result.setSecondDerivative(FixedEvaluation.getFixed());
        return this.answeredOrder === 2;
    }
    public override tryEvaluateUpToThirdDerivative(
        parameter: number,
        result: DifferentiableCurve.ValuesUpToThirdDerivative,
    ): boolean {
        result.setThirdDerivative(FixedEvaluation.getFixed());
        return this.answeredOrder === 3;
    }
    public override tryEvaluateDerivative(parameter: number, derivativeOrder: number, result: Vector3Dd[]): boolean {
        result[0] = FixedEvaluation.getFixed();
        return this.answeredOrder === 4;
    }
    public override validate(_user: DifferentiableCurve): void {
        this.validations++;
        if (this.rejectsTheCurve) {
            throw new IllegalArgumentException("FixedEvaluation");
        }
    }
}

class Expected {
    public readonly distribution: BSplineKnotDistribution;
    public readonly continuity: ContinuityOrder;
    public readonly firstKnot: number;
    public readonly lastKnot: number;
    public constructor(
        distribution: BSplineKnotDistribution,
        continuity: ContinuityOrder,
        firstKnot: number,
        lastKnot: number,
    ) {
        this.distribution = distribution;
        this.continuity = continuity;
        this.firstKnot = firstKnot;
        this.lastKnot = lastKnot;
    }
}

function expectLocated(
    curve: NurbsCurve,
    parameter: number,
    withRepetition: boolean,
    first: number,
    last: number,
): void {
    const firstKnot = Int32Array.of(-1);
    const lastKnot = Int32Array.of(-1);
    curve.locateUParameter(parameter, 1e-6, firstKnot, lastKnot, withRepetition);
    expect(firstKnot[0]!, "parameter " + parameter).toBe(first);
    expect(lastKnot[0]!, "parameter " + parameter).toBe(last);
}

function expectAnswer(
    curve: NurbsCurve,
    answeredOrder: number,
    order: number,
    derivative: number,
    value: Vector3Dd,
): void {
    const expected =
        order === answeredOrder
            ? FixedEvaluation.getFixed()
            : NurbsTestReference.curveDerivative(curve, 0.4, derivative);
    expectNear(expected, value, "value", 0.4);
}

describe("NurbsCurveEvaluationTest", () => {
    it("PointsAndDerivativesAreTheOnesOfTheDefinition", () => {
        for (const direction of NurbsTestReference.getNurbsTestDirections()) {
            for (const rational of [false, true]) {
                const curve = new SampleNurbsCurve(direction, rational);
                expect(curve.isRational()).toBe(rational);
                for (const parameter of NurbsTestReference.getNurbsTestParameters(
                    curve.getKnotSequence(),
                    direction.degree,
                )) {
                    const expected: Vector3Dd[] = new Array<Vector3Dd>(4);
                    for (let order = 0; order <= 3; order++) {
                        expected[order] = NurbsTestReference.curveDerivative(curve, parameter, order);
                    }
                    expectNear(expected[0]!, curve.evaluatePoint(parameter), "point", parameter);

                    const firstValues = curve.computeUpToFirstDerivative(parameter);
                    expectNear(expected[0]!, firstValues.getPoint(), "point of D1", parameter);
                    expectNear(expected[1]!, firstValues.getFirstDerivative(), "first derivative of D1", parameter);

                    const secondValues = curve.computeUpToSecondDerivative(parameter);
                    expectNear(expected[0]!, secondValues.getPoint(), "point of D2", parameter);
                    expectNear(expected[1]!, secondValues.getFirstDerivative(), "first derivative of D2", parameter);
                    expectNear(expected[2]!, secondValues.getSecondDerivative(), "second derivative of D2", parameter);

                    const thirdValues = curve.computeUpToThirdDerivative(parameter);
                    expectNear(expected[0]!, thirdValues.getPoint(), "point of D3", parameter);
                    expectNear(expected[1]!, thirdValues.getFirstDerivative(), "first derivative of D3", parameter);
                    expectNear(expected[2]!, thirdValues.getSecondDerivative(), "second derivative of D3", parameter);
                    expectNear(expected[3]!, thirdValues.getThirdDerivative(), "third derivative of D3", parameter);

                    // Also the orders greater than the degree, that are not zero only in a rational curve
                    for (let order = 1; order <= 5; order++) {
                        expectNear(
                            NurbsTestReference.curveDerivative(curve, parameter, order),
                            curve.evaluateDerivative(parameter, order),
                            "derivative",
                            parameter,
                        );
                    }
                }
            }
        }
    });

    it("TheEndOfTheDomainBelongsToTheLastInterval", () => {
        for (const direction of NurbsTestReference.getNurbsTestDirections()) {
            if (direction.periodic) {
                continue;
            }
            const curve = new SampleNurbsCurve(direction, true);
            const end = curve.getLastParameter();
            const result = curve.evaluateUpToThirdDerivative(end);
            expectNear(NurbsTestReference.curveDerivative(curve, end, 0), result.getPoint(), "point", end);
            expectNear(
                NurbsTestReference.curveDerivative(curve, end, 1),
                result.getFirstDerivative(),
                "first derivative",
                end,
            );
            expectNear(
                NurbsTestReference.curveDerivative(curve, end, 2),
                result.getSecondDerivative(),
                "second derivative",
                end,
            );
            expectNear(
                NurbsTestReference.curveDerivative(curve, end, 3),
                result.getThirdDerivative(),
                "third derivative",
                end,
            );
            expectNear(curve.getEndPoint(), result.getPoint(), "end point", end);
            expectNear(
                curve.getStartPoint(),
                curve.evaluatePoint(curve.getFirstParameter()),
                "start point",
                curve.getFirstParameter(),
            );
        }
    });

    it("OutsideOfTheDomainTheEndPolynomialsContinue", () => {
        for (const direction of NurbsTestReference.getNurbsTestDirections()) {
            if (direction.periodic) {
                continue;
            }
            const curve = new SampleNurbsCurve(direction, false);
            for (const parameter of [curve.getFirstParameter() - 0.4, curve.getLastParameter() + 0.4]) {
                const result = curve.evaluateUpToSecondDerivative(parameter);
                expectNear(
                    NurbsTestReference.curveDerivative(curve, parameter, 0),
                    result.getPoint(),
                    "point",
                    parameter,
                );
                expectNear(
                    NurbsTestReference.curveDerivative(curve, parameter, 1),
                    result.getFirstDerivative(),
                    "first derivative",
                    parameter,
                );
                expectNear(
                    NurbsTestReference.curveDerivative(curve, parameter, 2),
                    result.getSecondDerivative(),
                    "second derivative",
                    parameter,
                );
            }
        }
    });

    it("APeriodicCurveRepeatsInEveryPeriod", () => {
        for (const direction of NurbsTestReference.getNurbsTestDirections()) {
            if (!direction.periodic) {
                continue;
            }
            const curve = new SampleNurbsCurve(direction, true);
            const period = curve.getPeriod();
            expect(period).toBe(direction.knotValues[direction.knotValues.length - 1]! - direction.knotValues[0]!);
            expect(curve.isClosed()).toBe(true);
            for (const parameter of [1.25, 2.5, 3.75]) {
                for (const numberOfPeriods of [-3, -1, 1, 2]) {
                    const shifted = parameter + numberOfPeriods * period;
                    const normalized = curve.normalizeParameter(shifted);
                    expect(Math.abs(normalized - parameter)).toBeLessThanOrEqual(1e-14);
                    const result = curve.evaluateUpToThirdDerivative(shifted);
                    expectNear(
                        NurbsTestReference.curveDerivative(curve, parameter, 0),
                        result.getPoint(),
                        "point",
                        shifted,
                    );
                    expectNear(
                        NurbsTestReference.curveDerivative(curve, parameter, 3),
                        result.getThirdDerivative(),
                        "third derivative",
                        shifted,
                    );
                    expectNear(
                        NurbsTestReference.curveDerivative(curve, parameter, 2),
                        curve.evaluateDerivative(shifted, 2),
                        "derivative",
                        shifted,
                    );
                }
            }
        }
    });

    it("LocalEvaluationUsesThePolynomialOfTheInterval", () => {
        for (const direction of NurbsTestReference.getNurbsTestDirections()) {
            for (const rational of [false, true]) {
                const curve = new SampleNurbsCurve(direction, rational);
                for (let knotIndex = curve.getFirstUKnotIndex(); knotIndex < curve.getLastUKnotIndex(); knotIndex++) {
                    const start = curve.getKnot(knotIndex);
                    const length = curve.getKnot(knotIndex + 1) - start;
                    const span = NurbsTestReference.findSpanOfKnot(curve.getKnotSequence(), start);
                    for (const share of [0.0, 0.4, 1.0]) {
                        const parameter = start + share * length;
                        const expected: Vector3Dd[] = new Array<Vector3Dd>(4);
                        for (let order = 0; order <= 3; order++) {
                            expected[order] = NurbsTestReference.curveDerivativeInSpan(curve, span, parameter, order);
                        }
                        expectNear(
                            expected[0]!,
                            curve.evaluateLocalPoint(parameter, knotIndex, knotIndex + 1),
                            "point",
                            parameter,
                        );
                        expectNear(
                            expected[0]!,
                            curve.computeLocalPoint(parameter, knotIndex, knotIndex + 1),
                            "point of D0",
                            parameter,
                        );
                        const firstValues = curve.computeLocalUpToFirstDerivative(parameter, knotIndex, knotIndex + 1);
                        expectNear(expected[0]!, firstValues.getPoint(), "point of D1", parameter);
                        expectNear(expected[1]!, firstValues.getFirstDerivative(), "first derivative of D1", parameter);
                        const secondValues = curve.computeLocalUpToSecondDerivative(
                            parameter,
                            knotIndex,
                            knotIndex + 1,
                        );
                        expectNear(
                            expected[1]!,
                            secondValues.getFirstDerivative(),
                            "first derivative of D2",
                            parameter,
                        );
                        expectNear(
                            expected[2]!,
                            secondValues.getSecondDerivative(),
                            "second derivative of D2",
                            parameter,
                        );
                        const thirdValues = curve.computeLocalUpToThirdDerivative(parameter, knotIndex, knotIndex + 1);
                        expectNear(expected[0]!, thirdValues.getPoint(), "point of D3", parameter);
                        expectNear(
                            expected[2]!,
                            thirdValues.getSecondDerivative(),
                            "second derivative of D3",
                            parameter,
                        );
                        expectNear(expected[3]!, thirdValues.getThirdDerivative(), "third derivative of D3", parameter);
                        expectNear(
                            expected[2]!,
                            curve.evaluateLocalDerivative(parameter, knotIndex, knotIndex + 1, 2),
                            "derivative",
                            parameter,
                        );
                    }
                }
            }
        }
    });

    it("WrongArgumentsOfTheEvaluationThrow", () => {
        const curve = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections()[2]!, false);
        expect(() => curve.evaluateDerivative(0.5, 0)).toThrow(IllegalArgumentException);
        expect(() => curve.evaluateLocalPoint(0.5, 2, 2)).toThrow(InvalidBSplineException);
        expect(() => curve.computeLocalUpToFirstDerivative(0.5, 2, 2)).toThrow(InvalidBSplineException);
    });

    it("ACircleIsExact", () => {
        const circle = new CircleCurve();
        for (let sample = 0; sample < 40; sample++) {
            const parameter = sample / 10.0;
            const result = circle.evaluateUpToSecondDerivative(parameter);
            const tangent = result.getFirstDerivative();
            expect(Math.abs(result.getPoint().length() - 1.0)).toBeLessThanOrEqual(1e-15);
            expect(Math.abs(result.getPoint().dotProduct(tangent) - 0.0)).toBeLessThanOrEqual(1e-14);
            // The curvature of a circle of radius 1
            expect(
                Math.abs(
                    tangent.crossProduct(result.getSecondDerivative()).z() / Math.pow(tangent.length(), 3.0) - 1.0,
                ),
            ).toBeLessThanOrEqual(1e-13);
        }
        expect(circle.isClosed()).toBe(true);
        expect(circle.isPeriodic()).toBe(false);
    });

    it("TangentContinuityLooksAtTheDirectionsAndNotOnlyAtTheKnots", () => {
        const circle = new CircleCurve();
        expect(circle.getContinuity()).toBe(ContinuityOrder.CONTINUITY_C0);
        expect(circle.hasContinuityOrder(1)).toBe(false);
        expect(circle.isTangentContinuous(0.0, 4.0, 1e-10)).toBe(true);
        circle.setPeriodic();
        expect(circle.isTangentContinuous(3.5, 4.5, 1e-10)).toBe(true);

        // The poles 1, 2 and 3 of a polyline are not in a line
        const polyline = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections()[0]!, false);
        expect(polyline.isTangentContinuous(0.0, 3.0, 1e-3)).toBe(false);
        expect(polyline.isTangentContinuous(0.5, 1.5, 1e-3)).toBe(false);
        expect(polyline.isTangentContinuous(1.2, 1.8, 1e-3)).toBe(true);
        expect(polyline.isTangentContinuous(0.0, 3.0, PI)).toBe(true);
        polyline.setPole(2, polyline.getPole(1));
        expect(polyline.isTangentContinuous(0.0, 3.0, PI)).toBe(false); // there is no tangent
    });

    it("ThePeriodicSeamIsAlsoAKnot", () => {
        // A triangle that starts at a vertex: the seam is as much a corner as the knots 1 and 2
        const triangle = new NurbsTestDirection(1, [0.0, 1.0, 2.0, 3.0], [1, 1, 1, 1], true);
        const curve = new SampleNurbsCurve(triangle, false);
        expect(curve.isTangentContinuous(0.2, 0.8, 1e-3)).toBe(true);
        expect(curve.isTangentContinuous(3.2, 3.8, 1e-3)).toBe(true);
        expect(curve.isTangentContinuous(2.5, 3.5, 1e-3)).toBe(false);
        expect(curve.isTangentContinuous(-0.5, 0.5, 1e-3)).toBe(false);
        expect(curve.isTangentContinuous(0.0, 0.5, 1e-3)).toBe(false);
        expect(curve.isTangentContinuous(0.2, 9.1, 1e-3)).toBe(false);
    });

    it("KnotsDefineTheFormAndTheContinuity", () => {
        const expected: Expected[] = [
            new Expected(
                BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER,
                ContinuityOrder.CONTINUITY_C0,
                1,
                4,
            ),
            new Expected(
                BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER,
                ContinuityOrder.CONTINUITY_CN,
                1,
                2,
            ),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM, ContinuityOrder.CONTINUITY_C1, 1, 4),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_UNIFORM, ContinuityOrder.CONTINUITY_C2, 4, 7),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM, ContinuityOrder.CONTINUITY_C2, 1, 3),
            new Expected(
                BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER,
                ContinuityOrder.CONTINUITY_CN,
                1,
                2,
            ),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM, ContinuityOrder.CONTINUITY_C1, 1, 4),
            new Expected(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM, ContinuityOrder.CONTINUITY_C1, 1, 4),
        ];
        const directions: NurbsTestDirection[] = NurbsTestReference.getNurbsTestDirections();
        for (let index = 0; index < directions.length; index++) {
            const curve = new SampleNurbsCurve(directions[index]!, false);
            expect(curve.getKnotDistribution()).toBe(expected[index]!.distribution);
            expect(curve.getContinuity()).toBe(expected[index]!.continuity);
            expect(curve.getFirstUKnotIndex()).toBe(expected[index]!.firstKnot);
            expect(curve.getLastUKnotIndex()).toBe(expected[index]!.lastKnot);
            expect(curve.getFirstParameter()).toBe(curve.getKnot(expected[index]!.firstKnot));
            expect(curve.getLastParameter()).toBe(curve.getKnot(expected[index]!.lastKnot));
        }
    });

    it("FlatKnotsOfAPeriodicCurveContinueBeforeAndAfterThePeriod", () => {
        const curve = new SampleNurbsCurve(new NurbsTestDirection(2, [0.0, 1.0, 3.0, 4.0], [1, 1, 1, 1], true), false);
        const expected = Float64Array.of(-3.0, -1.0, 0.0, 1.0, 3.0, 4.0, 5.0, 7.0);
        expect(curve.getKnotSequence().getLength()).toBe(8);
        for (let index = 1; index <= 8; index++) {
            expect(curve.getKnotSequence().getValue(index), "index " + index).toBe(expected[index - 1]!);
        }
    });

    it("LocateFindsTheKnotsAroundTheParameter", () => {
        // knots 0, 1, 2.5 and 3, multiplicities 4, 1, 2 and 4
        const curve = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections()[2]!, false);
        expectLocated(curve, 1.7, false, 2, 3);
        expectLocated(curve, 1.0 + 1e-7, false, 2, 2);
        expectLocated(curve, 1.0 - 1e-7, false, 2, 2);
        expectLocated(curve, -1.0, false, 0, 1);
        expectLocated(curve, 4.0, false, 4, 5);
        expectLocated(curve, 3.0, false, 4, 4);
        expectLocated(curve, 1.7, true, 5, 6);

        // knots 0, 1, 3 and 4
        const periodic = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections()[6]!, false);
        const firstKnot = Int32Array.of(0);
        const lastKnot = Int32Array.of(0);
        periodic.locateUParameter(4.0 + 2.0, 1e-6, firstKnot, lastKnot);
        expect(firstKnot[0]!).toBe(2);
        expect(lastKnot[0]!).toBe(3);
    });

    it("ResolutionLimitsTheDistanceBetweenPoints", () => {
        for (const direction of NurbsTestReference.getNurbsTestDirections()) {
            for (const rational of [false, true]) {
                const curve = new SampleNurbsCurve(direction, rational);
                const tolerance = 0.01;
                const parametricTolerance = curve.computeParametricTolerance(tolerance);
                expect(parametricTolerance).toBeGreaterThan(0.0);
                let maximumSpeed = 0.0;
                for (let sample = 0; sample < 500; sample++) {
                    const parameter =
                        curve.getFirstParameter() +
                        ((curve.getLastParameter() - curve.getFirstParameter()) * sample) / 500.0;
                    maximumSpeed = Math.max(
                        maximumSpeed,
                        curve.evaluateUpToFirstDerivative(parameter).getFirstDerivative().length(),
                    );
                }
                expect(maximumSpeed * parametricTolerance).toBeLessThanOrEqual(tolerance * (1.0 + 1e-12));
                // It is a bound, but not a useless one
                expect(maximumSpeed * parametricTolerance).toBeGreaterThanOrEqual(tolerance * 0.02);
            }
        }
    });

    it("ResolutionIsComputedAgainAfterAChange", () => {
        const poles = new RangedArray<Vector3Dd>(1, 2);
        poles.setValue(1, new Vector3Dd(0.0, 0.0, 0.0));
        poles.setValue(2, new Vector3Dd(4.0, 0.0, 0.0));
        const line = new NurbsCurve(
            poles,
            NurbsTestDirection.toArrayOfDoubles([0.0, 1.0]),
            NurbsTestDirection.toArrayOfInts([2, 2]),
            1,
        );
        let parametricTolerance = line.computeParametricTolerance(1.0);
        expect(parametricTolerance).toBe(0.25);
        line.setPole(2, new Vector3Dd(8.0, 0.0, 0.0));
        parametricTolerance = line.computeParametricTolerance(1.0);
        expect(parametricTolerance).toBe(0.125);
    });

    it("TheAlternateEvaluationIsAskedFirst", () => {
        for (let answeredOrder = -1; answeredOrder <= 4; answeredOrder++) {
            const curve = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections()[2]!, true);
            const alternate = new FixedEvaluation(answeredOrder);
            curve.setAlternateEvaluation(alternate);
            expect(alternate.validations).toBe(1);
            expect(curve.getAlternateEvaluation()).toBe(alternate);

            expectAnswer(curve, answeredOrder, 0, 0, curve.evaluatePoint(0.4));
            expectAnswer(curve, answeredOrder, 1, 1, curve.evaluateUpToFirstDerivative(0.4).getFirstDerivative());
            expectAnswer(curve, answeredOrder, 2, 2, curve.evaluateUpToSecondDerivative(0.4).getSecondDerivative());
            expectAnswer(curve, answeredOrder, 3, 3, curve.evaluateUpToThirdDerivative(0.4).getThirdDerivative());
            expectAnswer(curve, answeredOrder, 4, 2, curve.evaluateDerivative(0.4, 2));
        }
    });

    it("TheAlternateEvaluationIsForgottenWithTheShape", () => {
        const curve = new SampleNurbsCurve(NurbsTestReference.getNurbsTestDirections()[2]!, false);
        const alternate = new FixedEvaluation(0);
        curve.setAlternateEvaluation(alternate);
        const copy = curve.copy();
        expect(copy.getAlternateEvaluation()).toBe(alternate);

        curve.increaseDegree(3); // it changes nothing
        expect(curve.hasAlternateEvaluation()).toBe(true);
        curve.setPole(1, new Vector3Dd(9.0, 9.0, 9.0));
        expect(curve.hasAlternateEvaluation()).toBe(false);
        expectNear(new Vector3Dd(9.0, 9.0, 9.0), curve.evaluatePoint(0.0), "point", 0.0);
        expect(copy.hasAlternateEvaluation()).toBe(true);

        alternate.rejectsTheCurve = true;
        expect(() => curve.setAlternateEvaluation(alternate)).toThrow(IllegalArgumentException);
        expect(curve.hasAlternateEvaluation()).toBe(false);
        curve.setAlternateEvaluation(null);
        expect(curve.hasAlternateEvaluation()).toBe(false);
    });
});
