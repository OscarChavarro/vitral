import { describe, expect, it } from "vitest";
import { IndexOutOfBoundsException } from "java/lang/IndexOutOfBoundsException.js";
import { NoSuchElementException } from "java/util/NoSuchElementException.js";
import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { InvalidNurbsSegmentException } from "vsdk/toolkit/environment/geometry/curve/nurbs/InvalidNurbsSegmentException.js";
import { NurbsCurve } from "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { BSplineKnotDistribution } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.js";
import { InvalidBSplineException } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { ContinuityOrder } from "vsdk/toolkit/mathCore/numerics/ContinuityOrder.js";
import { NurbsTestDirection } from "../../NurbsTestDirection.js";
import { NurbsTestReference } from "../../NurbsTestReference.js";
import { SampleNurbsCurve } from "../../SampleNurbsCurve.js";

const TOLERANCE = 1e-9;

/** Both curves have the same points in an interval of the parameters. */
function expectSameShape(expected: NurbsCurve, curve: NurbsCurve, first: number, last: number): void {
    let greatestDistance = 0.0;
    let farthest = first;
    for (let sample = 0; sample <= 40; sample++) {
        const parameter = first + ((last - first) * sample) / 40.0;
        const distance = curve.evaluatePoint(parameter).distance(expected.evaluatePoint(parameter));
        if (!(distance <= greatestDistance)) {
            greatestDistance = distance;
            farthest = parameter;
        }
    }
    expect(greatestDistance, "at " + farthest).toBeLessThanOrEqual(TOLERANCE);
}

function expectSameShapeAndDomain(expected: NurbsCurve, curve: NurbsCurve): void {
    expect(Math.abs(curve.getFirstParameter() - expected.getFirstParameter())).toBeLessThanOrEqual(1e-14);
    expect(Math.abs(curve.getLastParameter() - expected.getLastParameter())).toBeLessThanOrEqual(1e-14);
    expectSameShape(expected, curve, expected.getFirstParameter(), expected.getLastParameter());
}

type SampleFunction = (direction: NurbsTestDirection, rational: boolean) => void;

/** Calls a function with each direction, with weights and without them. */
function forEachSample(action: SampleFunction): void {
    for (const direction of NurbsTestReference.getNurbsTestDirections()) {
        for (const rational of [false, true]) {
            action(direction, rational);
        }
    }
}

const CUBIC = new NurbsTestDirection(3, [0.0, 1.0, 2.0, 3.0, 4.0], [4, 1, 1, 1, 4], false);

const PERIODIC_CUBIC = new NurbsTestDirection(3, [0.0, 1.0, 2.0, 3.0, 4.0, 5.0], [1, 1, 1, 1, 1, 1], true);

function insertAt2(curve: NurbsCurve, multiplicity: number, addMultiplicities: boolean): number {
    curve.insertKnots(
        NurbsTestDirection.toArrayOfDoubles([2.0]),
        NurbsTestDirection.toArrayOfInts([multiplicity]),
        0.0,
        addMultiplicities,
    );
    return curve.getMultiplicity(3);
}

function build(sample: NurbsCurve, weights: RangedArrayOfDoubles, checkRational: boolean): boolean {
    return new NurbsCurve(
        sample.getPoles(),
        weights,
        CUBIC.getKnots(),
        CUBIC.getMultiplicities(),
        3,
        false,
        checkRational,
    ).isRational();
}

describe("NurbsCurveModificationTest", () => {
    it("IncreaseDegreeKeepsTheShapeAndTheContinuity", () => {
        forEachSample((direction, rational) => {
            const original = new SampleNurbsCurve(direction, rational);
            for (const step of [1, 3]) {
                const curve = new SampleNurbsCurve(direction, rational);
                curve.increaseDegree(direction.degree + step);
                expect(curve.getDegree()).toBe(direction.degree + step);
                expect(curve.isRational()).toBe(rational);
                expect(curve.isPeriodic()).toBe(direction.periodic);
                expectSameShapeAndDomain(original, curve);
                const maximumOrder = original.getContinuity() === ContinuityOrder.CONTINUITY_CN ? 0 : direction.degree;
                for (let order = 0; order <= maximumOrder; order++) {
                    expect(curve.hasContinuityOrder(order), "order " + order).toBe(original.hasContinuityOrder(order));
                }
            }
        });
    });

    it("IncreaseDegreeOfAPeriodicCurveWithSymmetricKnots", () => {
        for (const multiplicities of [
            [1, 1, 1, 1, 1],
            [2, 1, 1, 1, 2],
            [1, 2, 1, 2, 1],
            [2, 2, 2, 2, 2],
        ]) {
            const direction = new NurbsTestDirection(2, [0.0, 1.0, 2.0, 3.0, 4.0], multiplicities, true);
            const original = new SampleNurbsCurve(direction, true);
            const curve = new SampleNurbsCurve(direction, true);
            curve.increaseDegree(4);
            expect(curve.isPeriodic()).toBe(true);
            expect(curve.getMultiplicity(2)).toBe(multiplicities[1]! + 2);
            expectSameShapeAndDomain(original, curve);
        }
    });

    it("IncreaseDegreeOfAPeriodicCurveWithAsymmetricKnots", () => {
        for (const multiplicities of [
            [2, 1, 1, 2, 2],
            [2, 2, 1, 1, 2],
        ]) {
            const direction = new NurbsTestDirection(2, [0.0, 1.0, 2.0, 3.0, 4.0], multiplicities, true);
            const original = new SampleNurbsCurve(direction, false);
            const curve = new SampleNurbsCurve(direction, false);
            curve.increaseDegree(3);
            expectSameShapeAndDomain(original, curve);
        }
    });

    it("MultiplicitiesOfKnotsOutOfTheDomainAreRejected", () => {
        forEachSample((direction, rational) => {
            const original = new SampleNurbsCurve(direction, rational);
            const curve = new SampleNurbsCurve(direction, rational);
            const first = curve.getFirstUKnotIndex();
            const last = curve.getLastUKnotIndex();
            for (const index of [-1, 0, first - 1, last + 1, last + 20]) {
                expect(() => curve.increaseMultiplicity(index, 2)).toThrow(IndexOutOfBoundsException);
                expect(() => curve.incrementMultiplicity(index, index, 1)).toThrow(IndexOutOfBoundsException);
            }
            expect(() => curve.increaseMultiplicity(first, last + 1, 2)).toThrow(IndexOutOfBoundsException);
            expect(() => curve.incrementMultiplicity(first - 1, last, 1)).toThrow(IndexOutOfBoundsException);
            expect(curve.getNumberOfPoles()).toBe(original.getNumberOfPoles());
            expectSameShapeAndDomain(original, curve);
        });
    });

    it("IncreaseDegreeHasLimits", () => {
        const original = new SampleNurbsCurve(CUBIC, true);
        const curve = new SampleNurbsCurve(CUBIC, true);
        expect(() => curve.increaseDegree(2)).toThrow(InvalidBSplineException);
        expect(() => curve.increaseDegree(NurbsCurve.getMaximumDegree() + 1)).toThrow(InvalidBSplineException);
        expect(curve.getDegree()).toBe(3);
        curve.increaseDegree(NurbsCurve.getMaximumDegree());
        expect(curve.getDegree()).toBe(25);
        expectSameShapeAndDomain(original, curve);
    });

    it("InsertedKnotsKeepTheShape", () => {
        forEachSample((direction, rational) => {
            const original = new SampleNurbsCurve(direction, rational);
            const curve = new SampleNurbsCurve(direction, rational);
            const first = curve.getFirstParameter();
            const length = curve.getLastParameter() - first;
            curve.insertKnot(first + 0.37 * length);
            curve.insertKnot(first + 0.81 * length, direction.degree);
            expect(curve.getNumberOfPoles()).toBe(original.getNumberOfPoles() + 1 + direction.degree);
            expect(curve.getNumberOfKnots()).toBe(original.getNumberOfKnots() + 2);
            expectSameShapeAndDomain(original, curve);
        });
    });

    it("MultiplicitiesAreAddedOrReached", () => {
        const curve = new SampleNurbsCurve(CUBIC, false);
        expect(insertAt2(curve, 1, false)).toBe(1);
        expect(insertAt2(curve, 0, true)).toBe(1);
        expect(insertAt2(curve, 1, true)).toBe(2);
        expect(insertAt2(curve, 2, false)).toBe(2);
        expect(insertAt2(curve, 9, true)).toBe(3); // the degree is the limit

        curve.increaseMultiplicity(2, 2);
        expect(curve.getMultiplicity(2)).toBe(2);
        curve.increaseMultiplicity(2, 1);
        expect(curve.getMultiplicity(2)).toBe(2);
        curve.incrementMultiplicity(2, 4, 1);
        expect(curve.getMultiplicity(2)).toBe(3);
        expect(curve.getMultiplicity(3)).toBe(3);
        expect(curve.getMultiplicity(4)).toBe(2);
        curve.increaseMultiplicity(2, 4, 3);
        expect(curve.getKnotDistribution()).toBe(BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER);
        expectSameShapeAndDomain(new SampleNurbsCurve(CUBIC, false), curve);
        // The joins of the arcs of Bezier are poles
        expect(curve.getPole(4).distance(curve.evaluatePoint(1.0))).toBeLessThanOrEqual(TOLERANCE);
        expect(curve.getPole(7).distance(curve.evaluatePoint(2.0))).toBeLessThanOrEqual(TOLERANCE);

        expect(() => curve.insertKnot(-1.0)).toThrow(InvalidBSplineException);
        expect(() => curve.insertKnot(4.5)).toThrow(InvalidBSplineException);
    });

    it("RemoveKnotUndoesAnInsertion", () => {
        forEachSample((direction, rational) => {
            const original = new SampleNurbsCurve(direction, rational);
            const curve = new SampleNurbsCurve(direction, rational);
            const parameter = curve.getFirstParameter() + 0.37 * (curve.getLastParameter() - curve.getFirstParameter());
            curve.insertKnot(parameter, direction.degree);
            let knotIndex = 1;
            while (curve.getKnot(knotIndex) !== parameter) {
                knotIndex++;
            }
            expect(curve.removeKnot(knotIndex, direction.degree, 0.0)).toBe(true); // nothing to do
            if (direction.degree > 1) {
                expect(curve.removeKnot(knotIndex, 1, TOLERANCE)).toBe(true);
                expect(curve.getMultiplicity(knotIndex)).toBe(1);
                expectSameShapeAndDomain(original, curve);
            }
            expect(curve.removeKnot(knotIndex, 0, TOLERANCE)).toBe(true);
            expect(curve.getNumberOfKnots()).toBe(original.getNumberOfKnots());
            expect(curve.getNumberOfPoles()).toBe(original.getNumberOfPoles());
            for (let poleIndex = 1; poleIndex <= original.getNumberOfPoles(); poleIndex++) {
                expect(
                    curve.getPole(poleIndex).distance(original.getPole(poleIndex)),
                    "pole " + poleIndex,
                ).toBeLessThanOrEqual(TOLERANCE);
                expect(
                    Math.abs(curve.getWeight(poleIndex) - original.getWeight(poleIndex)),
                    "weight " + poleIndex,
                ).toBeLessThanOrEqual(TOLERANCE);
            }
        });
    });

    it("RemoveKnotOnlyChangesTheShapeWithinTheTolerance", () => {
        const curve = new SampleNurbsCurve(CUBIC, false);
        expect(curve.removeKnot(3, 0, 1e-3)).toBe(false);
        expect(curve.getNumberOfKnots()).toBe(5);
        expectSameShapeAndDomain(new SampleNurbsCurve(CUBIC, false), curve);

        expect(curve.removeKnot(3, 0, 100.0)).toBe(true);
        expect(curve.getNumberOfKnots()).toBe(4);
        expect(curve.getNumberOfPoles()).toBe(6);

        expect(() => curve.removeKnot(1, 0, 100.0)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.removeKnot(4, 0, 100.0)).toThrow(IndexOutOfBoundsException);
        expect(curve.removeKnot(2, -1, 100.0)).toBe(true);
        expect(curve.getNumberOfKnots()).toBe(4);
    });

    it("ReverseGoesThroughTheSamePoints", () => {
        forEachSample((direction, rational) => {
            const original = new SampleNurbsCurve(direction, rational);
            const curve = new SampleNurbsCurve(direction, rational);
            curve.reverse();
            expect(Math.abs(curve.getFirstParameter() - original.getFirstParameter())).toBeLessThanOrEqual(1e-14);
            expect(Math.abs(curve.getLastParameter() - original.getLastParameter())).toBeLessThanOrEqual(1e-14);
            for (const parameter of NurbsTestReference.getNurbsTestParameters(
                original.getKnotSequence(),
                direction.degree,
            )) {
                expect(
                    curve
                        .evaluatePoint(original.getReversedParameter(parameter))
                        .distance(original.evaluatePoint(parameter)),
                    "parameter " + parameter,
                ).toBeLessThanOrEqual(TOLERANCE);
            }
            curve.reverse();
            expectSameShapeAndDomain(original, curve);
        });
    });

    it("SegmentKeepsTheShapeOfTheInterval", () => {
        forEachSample((direction, rational) => {
            const original = new SampleNurbsCurve(direction, rational);
            const first = original.getFirstParameter();
            const length = original.getLastParameter() - first;
            const ends: Float64Array[] = [
                Float64Array.of(0.2, 0.7),
                Float64Array.of(0.0, 0.5),
                Float64Array.of(0.5, 1.0),
                Float64Array.of(0.0, 1.0),
                Float64Array.of(0.41, 0.43),
            ];
            for (const interval of ends) {
                const curve = new SampleNurbsCurve(direction, rational);
                const start = first + interval[0]! * length;
                const end = first + interval[1]! * length;
                curve.segment(start, end);
                expect(curve.isPeriodic()).toBe(false);
                expect(Math.abs(curve.getFirstParameter() - start)).toBeLessThanOrEqual(1e-14);
                expect(Math.abs(curve.getLastParameter() - end)).toBeLessThanOrEqual(1e-14);
                expect(curve.getMultiplicity(1)).toBe(direction.degree + 1);
                expect(curve.getMultiplicity(curve.getNumberOfKnots())).toBe(direction.degree + 1);
                expectSameShape(original, curve, start, end);
                expect(curve.getPole(1).distance(original.evaluatePoint(start))).toBeLessThanOrEqual(TOLERANCE);
            }
        });
    });

    it("SegmentOfAPeriodicCurveCanCrossTheSeam", () => {
        for (const rational of [false, true]) {
            const original = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            for (const start of [3.5, 4.0, -1.5, 8.5, 5.0]) {
                const curve = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
                curve.segment(start, start + 3.0);
                expect(Math.abs(curve.getFirstParameter() - start)).toBeLessThanOrEqual(1e-14);
                expect(Math.abs(curve.getLastParameter() - (start + 3.0))).toBeLessThanOrEqual(1e-14);
                expectSameShape(original, curve, start, start + 3.0);
            }
            const whole = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            whole.segment(1.5, 6.5);
            expectSameShape(original, whole, 1.5, 6.5);
        }
        const curve = new SampleNurbsCurve(PERIODIC_CUBIC, false);
        expect(() => curve.segment(0.0, 5.1)).toThrow(InvalidNurbsSegmentException);
        expect(() => curve.segment(2.0, 1.0)).toThrow(InvalidNurbsSegmentException);
        expectSameShapeAndDomain(new SampleNurbsCurve(PERIODIC_CUBIC, false), curve);

        const open = new SampleNurbsCurve(CUBIC, false);
        expect(() => open.segment(4.0, 4.0)).toThrow(InvalidNurbsSegmentException);
    });

    it("KnotsChangeTheParameterAndNotTheImageOfTheEnds", () => {
        const curve = new SampleNurbsCurve(CUBIC, true);
        const original = new SampleNurbsCurve(CUBIC, true);
        // An affine change of all the knots is a change of the parameter
        curve.setKnots(NurbsTestDirection.toArrayOfDoubles([10.0, 12.0, 14.0, 16.0, 18.0]));
        for (const parameter of [0.0, 0.7, 2.2, 4.0]) {
            expect(
                curve.evaluatePoint(10.0 + 2.0 * parameter).distance(original.evaluatePoint(parameter)),
            ).toBeLessThanOrEqual(TOLERANCE);
        }
        curve.setKnot(2, 13.0);
        expect(curve.getKnot(2)).toBe(13.0);
        expect(curve.getKnotSequence().getValue(5)).toBe(13.0);
        curve.setKnot(2, 11.0, 3);
        expect(curve.getKnot(2)).toBe(11.0);
        expect(curve.getMultiplicity(2)).toBe(3);
        expect(curve.getStartPoint().distance(original.getStartPoint())).toBeLessThanOrEqual(TOLERANCE);

        expect(() => curve.setKnot(2, 14.0)).toThrow(InvalidBSplineException);
        expect(() => curve.setKnot(2, 10.0)).toThrow(InvalidBSplineException);
        expect(() => curve.setKnot(0, 1.0)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.setKnot(6, 20.0)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.setKnots(NurbsTestDirection.toArrayOfDoubles([0.0, 2.0, 1.0, 3.0, 4.0]))).toThrow(
            InvalidBSplineException,
        );
        expect(() => curve.setKnots(NurbsTestDirection.toArrayOfDoubles([0.0, 1.0, 2.0]))).toThrow(
            InvalidBSplineException,
        );
        expect(curve.getKnot(1)).toBe(10.0);
    });

    it("APeriodicCurveCanBeOpenedAndClosedAgain", () => {
        for (const rational of [false, true]) {
            const original = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            const curve = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            curve.setNotPeriodic();
            expect(curve.isPeriodic()).toBe(false);
            expect(() => curve.getPeriod()).toThrow(NoSuchElementException);
            expect(curve.getStartPoint().distance(curve.getEndPoint())).toBeLessThanOrEqual(TOLERANCE);
            expectSameShapeAndDomain(original, curve);
            curve.setNotPeriodic();
            expectSameShapeAndDomain(original, curve);

            curve.setPeriodic();
            expect(curve.isPeriodic()).toBe(true);
            expect(curve.getNumberOfPoles()).toBe(original.getNumberOfPoles());
            expectSameShapeAndDomain(original, curve);
        }
    });

    it("OriginMovesToAnotherKnot", () => {
        for (const rational of [false, true]) {
            const original = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            for (let knotIndex = 1; knotIndex <= 6; knotIndex++) {
                const curve = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
                curve.setOrigin(knotIndex);
                expect(curve.getFirstParameter()).toBe(knotIndex - 1.0);
                expect(curve.getPeriod()).toBe(5.0);
                expect(curve.getNumberOfPoles()).toBe(original.getNumberOfPoles());
                expectSameShape(original, curve, 0.0, 10.0);
            }
        }
        const curve = new SampleNurbsCurve(PERIODIC_CUBIC, false);
        expect(() => curve.setOrigin(0)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.setOrigin(7)).toThrow(IndexOutOfBoundsException);
        const open = new SampleNurbsCurve(CUBIC, false);
        expect(() => open.setOrigin(2)).toThrow(NoSuchElementException);
        expect(() => open.setOrigin(1.0, 1e-9)).toThrow(NoSuchElementException);
    });

    it("OriginAtAParameterInsertsAKnotIfItIsNeeded", () => {
        for (const rational of [false, true]) {
            const original = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
            for (const parameter of [0.0, 2.0, 2.3, 2.8, 7.3, -1.6, 11.0, 5.0]) {
                const curve = new SampleNurbsCurve(PERIODIC_CUBIC, rational);
                curve.setOrigin(parameter, 1e-9);
                expect(curve.isPeriodic()).toBe(true);
                // The origin can be also the end of the period, that is the same point
                expect(
                    curve.evaluatePoint(curve.getFirstParameter()).distance(original.evaluatePoint(parameter)),
                ).toBeLessThanOrEqual(TOLERANCE);
                expect(Math.abs(curve.getPeriod() - 5.0)).toBeLessThanOrEqual(1e-14);
                expectSameShape(original, curve, 0.0, 10.0);
                expect(curve.getNumberOfPoles()).toBe(parameter === Math.trunc(parameter) ? 5 : 6);
            }
        }
    });

    it("PolesAndWeightsChangeTogetherOrAlone", () => {
        const curve = new SampleNurbsCurve(CUBIC, false);
        curve.setPole(3, new Vector3Dd(1.0, 2.0, 3.0), 4.0);
        expect(curve.getPole(3).z()).toBe(3.0);
        expect(curve.getWeight(3)).toBe(4.0);
        expect(curve.getWeight(2)).toBe(1.0);
        expect(curve.isRational()).toBe(true);
        expect(
            curve.evaluatePoint(1.3).distance(NurbsTestReference.curveDerivative(curve, 1.3, 0)),
        ).toBeLessThanOrEqual(TOLERANCE);
        curve.setWeight(3, 1.0);
        expect(curve.isRational()).toBe(false);

        expect(() => curve.setPole(0, new Vector3Dd(0.0, 0.0, 0.0))).toThrow(IndexOutOfBoundsException);
        expect(() => curve.setPole(8, new Vector3Dd(0.0, 0.0, 0.0))).toThrow(IndexOutOfBoundsException);
        expect(() => curve.setWeight(0, 2.0)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.setWeight(8, 2.0)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.setWeight(2, 0.0)).toThrow(InvalidBSplineException);
        expect(() => curve.setWeight(2, -1.0)).toThrow(InvalidBSplineException);
        expect(curve.isRational()).toBe(false);
    });

    it("ConstructorsRejectWrongWeights", () => {
        const sample = new SampleNurbsCurve(CUBIC, false);
        const weights = RangedArrayOfDoubles.filled(1, 7, 2.0);
        expect(build(sample, weights, true)).toBe(false); // equal weights are the same as none
        expect(build(sample, weights, false)).toBe(true);
        expect(() => build(sample, RangedArrayOfDoubles.filled(1, 6, 2.0), true)).toThrow(InvalidBSplineException);
        weights.setValue(4, 0.0);
        expect(() => build(sample, weights, true)).toThrow(InvalidBSplineException);
    });

    it("MovePointReachesTheTargetWithTheAllowedPoles", () => {
        const target = new Vector3Dd(-3.0, 8.0, 2.0);
        forEachSample((direction, rational) => {
            const original = new SampleNurbsCurve(direction, rational);
            for (const parameter of NurbsTestReference.getNurbsTestParameters(
                original.getKnotSequence(),
                direction.degree,
            )) {
                const curve = new SampleNurbsCurve(direction, rational);
                const first = Int32Array.of(-1);
                const last = Int32Array.of(-1);
                curve.movePoint(parameter, target, 1, curve.getNumberOfPoles(), first, last);
                expect(curve.evaluatePoint(parameter).distance(target), "parameter " + parameter).toBeLessThanOrEqual(
                    TOLERANCE,
                );
                for (let poleIndex = 1; poleIndex <= curve.getNumberOfPoles(); poleIndex++) {
                    const isMovable =
                        first[0]! <= last[0]!
                            ? poleIndex >= first[0]! && poleIndex <= last[0]!
                            : poleIndex >= first[0]! || poleIndex <= last[0]!;
                    if (!isMovable) {
                        expect(
                            curve.getPole(poleIndex).distance(original.getPole(poleIndex)),
                            parameter + ", pole " + poleIndex,
                        ).toBe(0.0);
                    }
                }
            }
        });
    });

    it("MovePointRespectsTheRangeOfPoles", () => {
        const original = new SampleNurbsCurve(CUBIC, true);
        const curve = new SampleNurbsCurve(CUBIC, true);
        const target = new Vector3Dd(-3.0, 8.0, 2.0);
        const first = Int32Array.of(-1);
        const last = Int32Array.of(-1);
        curve.movePoint(0.5, target, 6, 7, first, last); // they have no influence at 0.5
        expect(first[0]!).toBe(0);
        expect(last[0]!).toBe(0);
        expectSameShapeAndDomain(original, curve);

        curve.movePoint(0.5, target, 2, 3, first, last);
        expect(first[0]!).toBe(2);
        expect(last[0]!).toBe(3);
        expect(curve.evaluatePoint(0.5).distance(target)).toBeLessThanOrEqual(TOLERANCE);
        expect(curve.getPole(1).distance(original.getPole(1))).toBe(0.0);
        expect(curve.getPole(4).distance(original.getPole(4))).toBe(0.0);

        expect(() => curve.movePoint(0.5, target, 0, 3, first, last)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.movePoint(0.5, target, 1, 8, first, last)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.movePoint(0.5, target, 4, 3, first, last)).toThrow(IndexOutOfBoundsException);
    });

    it("MovePointAndTangentKeepsTheConditionsOfTheEnds", () => {
        const target = new Vector3Dd(4.0, 1.0, 2.0);
        const tangent = new Vector3Dd(1.0, -2.0, 0.5);
        for (const rational of [false, true]) {
            const original = new SampleNurbsCurve(CUBIC, rational);
            for (const condition of [-1, 0]) {
                for (const parameter of [1.5, 2.0, 2.6]) {
                    const curve = new SampleNurbsCurve(CUBIC, rational);
                    const errorStatus = curve.movePointAndTangent(
                        parameter,
                        target,
                        tangent,
                        1e-9,
                        condition,
                        condition,
                    );
                    expect(errorStatus).toBe(0);
                    const result = curve.evaluateUpToFirstDerivative(parameter);
                    expect(result.getPoint().distance(target)).toBeLessThanOrEqual(TOLERANCE);
                    expect(result.getFirstDerivative().distance(tangent)).toBeLessThanOrEqual(TOLERANCE);
                    if (condition === 0) {
                        expect(curve.getStartPoint().distance(original.getStartPoint())).toBeLessThanOrEqual(TOLERANCE);
                        expect(curve.getEndPoint().distance(original.getEndPoint())).toBeLessThanOrEqual(TOLERANCE);
                    }
                }
            }
        }
    });

    it("MovePointAndTangentNeedsEnoughPoles", () => {
        const bezier = new NurbsTestDirection(3, [0.0, 1.0], [4, 4], false);
        const original = new SampleNurbsCurve(bezier, false);
        const curve = new SampleNurbsCurve(bezier, false);
        const errorStatus = curve.movePointAndTangent(
            0.5,
            new Vector3Dd(1.0, 1.0, 1.0),
            new Vector3Dd(1.0, 0.0, 0.0),
            1e-9,
            1,
            1,
        );
        expect(errorStatus).not.toBe(0);
        expectSameShapeAndDomain(original, curve);
    });

    it("TransformMovesEveryPoint", () => {
        const matrix = new Matrix4x4d().translation(1.0, -2.0, 3.0).multiply(new Matrix4x4d().scale(2.0, 3.0, -1.0));
        forEachSample((direction, rational) => {
            const original = new SampleNurbsCurve(direction, rational);
            const curve = new SampleNurbsCurve(direction, rational);
            curve.transform(matrix);
            for (const parameter of NurbsTestReference.getNurbsTestParameters(
                original.getKnotSequence(),
                direction.degree,
            )) {
                expect(
                    curve.evaluatePoint(parameter).distance(matrix.multiply(original.evaluatePoint(parameter))),
                    "parameter " + parameter,
                ).toBeLessThanOrEqual(TOLERANCE);
            }
        });
    });

    it("ACopyIsEqualAndIndependent", () => {
        forEachSample((direction, rational) => {
            const curve = new SampleNurbsCurve(direction, rational);
            const copy = curve.copy();
            expect(curve.isEqual(copy, 0.0)).toBe(true);
            copy.setPole(1, curve.getPole(1).add(new Vector3Dd(0.0, 0.0, 0.01)));
            expect(curve.isEqual(copy, 0.001)).toBe(false);
            expect(curve.isEqual(copy, 0.1)).toBe(true);
            copy.setWeight(1, 7.0);
            expect(curve.isEqual(copy, 0.1)).toBe(false);
            expect(curve.getWeight(1)).not.toBe(7.0);
        });

        const curve = new SampleNurbsCurve(CUBIC, false);
        const otherDegree = curve.copy();
        otherDegree.increaseDegree(4);
        expect(curve.isEqual(otherDegree, 1e9)).toBe(false);
        const otherKnot = curve.copy();
        otherKnot.setKnot(3, 2.1);
        expect(curve.isEqual(otherKnot, 1e-3)).toBe(false);
    });
});
