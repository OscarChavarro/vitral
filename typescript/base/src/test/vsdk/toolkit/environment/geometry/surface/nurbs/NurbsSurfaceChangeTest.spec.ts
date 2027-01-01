import { describe, expect, it } from "vitest";
import { IndexOutOfBoundsException } from "java/lang/IndexOutOfBoundsException.js";
import { NoSuchElementException } from "java/util/NoSuchElementException.js";
import { RangedArray } from "vsdk/toolkit/common/dataStructures/RangedArray.js";
import { RangedArray2D } from "vsdk/toolkit/common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { InvalidNurbsSegmentException } from "vsdk/toolkit/environment/geometry/curve/nurbs/InvalidNurbsSegmentException.js";
import { NurbsSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { BSplineKnotDistribution } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.js";
import { InvalidBSplineException } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { NurbsTestDirection } from "../../NurbsTestDirection.js";
import { NurbsTestReference } from "../../NurbsTestReference.js";
import { SampleNurbsSurface } from "../../SampleNurbsSurface.js";

const TOLERANCE = 1e-9;

const QUADRATIC = new NurbsTestDirection(2, [0.0, 1.0, 3.0], [3, 1, 3], false);

const CUBIC = new NurbsTestDirection(3, [0.0, 1.0, 2.0, 3.0, 4.0], [4, 1, 1, 1, 4], false);

const PERIODIC_CUBIC = new NurbsTestDirection(3, [0.0, 1.0, 2.0, 3.0, 4.0, 5.0], [1, 1, 1, 1, 1, 1], true);

class Bounds {
    public readonly uFirst: number;
    public readonly uLast: number;
    public readonly vFirst: number;
    public readonly vLast: number;
    public constructor(uFirst: number, uLast: number, vFirst: number, vLast: number) {
        this.uFirst = uFirst;
        this.uLast = uLast;
        this.vFirst = vFirst;
        this.vLast = vLast;
    }
    public static of(surface: NurbsSurface): Bounds {
        const uFirst = Float64Array.of(0.0);
        const uLast = Float64Array.of(0.0);
        const vFirst = Float64Array.of(0.0);
        const vLast = Float64Array.of(0.0);
        surface.computeBounds(uFirst, uLast, vFirst, vLast);
        return new Bounds(uFirst[0]!, uLast[0]!, vFirst[0]!, vLast[0]!);
    }
}

/** Both surfaces have the same points in a rectangle of the parameters. */
function expectSameShape(expected: NurbsSurface, surface: NurbsSurface, bounds: Bounds = Bounds.of(expected)): void {
    let greatestDistance = 0.0;
    for (let uSample = 0; uSample <= 14; uSample++) {
        for (let vSample = 0; vSample <= 14; vSample++) {
            const uParameter = bounds.uFirst + ((bounds.uLast - bounds.uFirst) * uSample) / 14.0;
            const vParameter = bounds.vFirst + ((bounds.vLast - bounds.vFirst) * vSample) / 14.0;
            const distance = surface
                .evaluatePoint(uParameter, vParameter)
                .distance(expected.evaluatePoint(uParameter, vParameter));
            if (!(distance <= greatestDistance)) {
                greatestDistance = distance;
            }
        }
    }
    expect(greatestDistance).toBeLessThanOrEqual(TOLERANCE);
}

/**
 * Surface with a direction under test, that is the one of u or the one of v, and its operations: each test is the
 * same for both.
 * The other direction is quadratic.
 */
class DirectionSurface extends SampleNurbsSurface {
    private readonly inU: boolean;
    public constructor(direction: NurbsTestDirection, inU: boolean, rationalMode: number) {
        super(
            inU ? direction : QUADRATIC,
            inU ? QUADRATIC : direction,
            (rationalMode & 1) !== 0,
            (rationalMode & 2) !== 0,
        );
        this.inU = inU;
    }
    public getDegree(): number {
        return this.inU ? this.getUDegree() : this.getVDegree();
    }
    public getNumberOfPoles(): number {
        return this.inU ? this.getNumberOfUPoles() : this.getNumberOfVPoles();
    }
    public getNumberOfKnots(): number {
        return this.inU ? this.getNumberOfUKnots() : this.getNumberOfVKnots();
    }
    public getKnot(index: number): number {
        return this.inU ? this.getUKnot(index) : this.getVKnot(index);
    }
    public getMultiplicity(index: number): number {
        return this.inU ? this.getUMultiplicity(index) : this.getVMultiplicity(index);
    }
    public getFlatKnots(): RangedArrayOfDoubles {
        return this.inU ? this.getUKnotSequence() : this.getVKnotSequence();
    }
    public isPeriodic(): boolean {
        return this.inU ? this.isUPeriodic() : this.isVPeriodic();
    }
    public getFirst(): number {
        return this.inU ? Bounds.of(this).uFirst : Bounds.of(this).vFirst;
    }
    public getLast(): number {
        return this.inU ? Bounds.of(this).uLast : Bounds.of(this).vLast;
    }

    /** The point of a parameter of the direction, and of a fixed one of the other. */
    public evaluate(parameter: number): Vector3Dd {
        return this.inU ? this.evaluatePoint(parameter, 0.7) : this.evaluatePoint(0.7, parameter);
    }

    /** The bounds, with another interval in the direction. */
    public getBoundsWith(first: number, last: number): Bounds {
        const bounds = Bounds.of(this);
        return this.inU
            ? new Bounds(first, last, bounds.vFirst, bounds.vLast)
            : new Bounds(bounds.uFirst, bounds.uLast, first, last);
    }
    public increase(degree: number): void {
        if (this.inU) {
            this.increaseDegree(degree, 2);
        } else {
            this.increaseDegree(2, degree);
        }
    }
    public insert(parameter: number, multiplicity: number, addMultiplicities = true): void {
        if (this.inU) {
            this.insertUKnot(parameter, multiplicity, 0.0, addMultiplicities);
        } else {
            this.insertVKnot(parameter, multiplicity, 0.0, addMultiplicities);
        }
    }
    public remove(index: number, multiplicity: number, tolerance: number): boolean {
        return this.inU
            ? this.removeUKnot(index, multiplicity, tolerance)
            : this.removeVKnot(index, multiplicity, tolerance);
    }
    public increaseMultiplicities(first: number, last: number, multiplicity: number): void {
        if (this.inU) {
            this.increaseUMultiplicity(first, last, multiplicity);
        } else {
            this.increaseVMultiplicity(first, last, multiplicity);
        }
    }
    public incrementMultiplicities(first: number, last: number, step: number): void {
        if (this.inU) {
            this.incrementUMultiplicity(first, last, step);
        } else {
            this.incrementVMultiplicity(first, last, step);
        }
    }
    public reverse(): void {
        if (this.inU) {
            this.reverseU();
        } else {
            this.reverseV();
        }
    }
    public getReversed(parameter: number): number {
        return this.inU ? this.getUReversedParameter(parameter) : this.getVReversedParameter(parameter);
    }
    public cut(first: number, last: number, onlyIfNeeded = false): void {
        const bounds = this.getBoundsWith(first, last);
        if (onlyIfNeeded) {
            this.checkAndSegment(bounds.uFirst, bounds.uLast, bounds.vFirst, bounds.vLast);
        } else {
            this.segment(bounds.uFirst, bounds.uLast, bounds.vFirst, bounds.vLast);
        }
    }
    public setPeriodic(): void {
        if (this.inU) {
            this.setUPeriodic();
        } else {
            this.setVPeriodic();
        }
    }
    public setNotPeriodic(): void {
        if (this.inU) {
            this.setUNotPeriodic();
        } else {
            this.setVNotPeriodic();
        }
    }
    public setOrigin(index: number): void {
        if (this.inU) {
            this.setUOrigin(index);
        } else {
            this.setVOrigin(index);
        }
    }
    public setKnot(index: number, value: number, multiplicity?: number): void {
        if (multiplicity === undefined) {
            if (this.inU) {
                this.setUKnot(index, value);
            } else {
                this.setVKnot(index, value);
            }
        } else if (this.inU) {
            this.setUKnot(index, value, multiplicity);
        } else {
            this.setVKnot(index, value, multiplicity);
        }
    }
    public setKnots(values: RangedArrayOfDoubles): void {
        if (this.inU) {
            this.setUKnots(values);
        } else {
            this.setVKnots(values);
        }
    }
}

type SampleFunction = (direction: NurbsTestDirection, inU: boolean, rationalMode: number) => void;

/**
 * Calls a function with the arguments of a DirectionSurface: each direction as u and as v, without weights and with
 * them.
 */
function forEachSample(directions: NurbsTestDirection[], action: SampleFunction): void {
    for (const direction of directions) {
        for (const inU of [true, false]) {
            for (let rationalMode = 0; rationalMode < 4; rationalMode++) {
                action(direction, inU, rationalMode);
            }
        }
    }
}

function build(poles: RangedArray2D<Vector3Dd>, weights: RangedArray2DOfDoubles): NurbsSurface {
    return new NurbsSurface(
        poles,
        weights,
        QUADRATIC.getKnots(),
        CUBIC.getKnots(),
        QUADRATIC.getMultiplicities(),
        CUBIC.getMultiplicities(),
        2,
        3,
    );
}

describe("NurbsSurfaceChangeTest", () => {
    it("IncreaseDegreeKeepsTheShape", () => {
        forEachSample(
            [NurbsTestReference.getNurbsTestDirections()[2]!, CUBIC, PERIODIC_CUBIC],
            (direction, inU, rationalMode) => {
                const original = new DirectionSurface(direction, inU, rationalMode);
                const surface = new DirectionSurface(direction, inU, rationalMode);
                surface.increase(5);
                expect(surface.getDegree()).toBe(5);
                expect(surface.getNumberOfKnots()).toBe(original.getNumberOfKnots());
                expect(surface.getMultiplicity(2)).toBe(original.getMultiplicity(2) + 2);
                expect(surface.isURational()).toBe(original.isURational());
                expect(surface.isVRational()).toBe(original.isVRational());
                expectSameShape(original, surface);
                expect(() => surface.increase(4)).toThrow(InvalidBSplineException);
                expect(() => surface.increase(NurbsSurface.getMaximumDegree() + 1)).toThrow(InvalidBSplineException);
            },
        );
    }, 120_000);

    it("InsertedKnotsCanBeRemoved", () => {
        forEachSample(NurbsTestReference.getNurbsTestDirections(), (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            const surface = new DirectionSurface(direction, inU, rationalMode);
            const parameter = surface.getFirst() + 0.37 * (surface.getLast() - surface.getFirst());
            surface.insert(parameter, direction.degree);
            expect(surface.getNumberOfPoles()).toBe(original.getNumberOfPoles() + direction.degree);
            expectSameShape(original, surface);

            let knotIndex = 1;
            while (surface.getKnot(knotIndex) !== parameter) {
                knotIndex++;
            }
            expect(surface.remove(knotIndex, 0, TOLERANCE)).toBe(true);
            expect(surface.getNumberOfKnots()).toBe(original.getNumberOfKnots());
            expect(surface.getNumberOfPoles()).toBe(original.getNumberOfPoles());
            expectSameShape(original, surface);
        });
    }, 120_000);

    it("RemoveKnotOnlyChangesTheShapeWithinTheTolerance", () => {
        forEachSample([CUBIC], (direction, inU, rationalMode) => {
            const surface = new DirectionSurface(direction, inU, rationalMode);
            expect(surface.remove(3, 0, 1e-3)).toBe(false);
            expect(surface.getNumberOfKnots()).toBe(5);
            expectSameShape(new DirectionSurface(direction, inU, rationalMode), surface);
            expect(surface.remove(3, 1, 0.0)).toBe(true); // it has that multiplicity already
            expect(surface.remove(3, -1, 0.0)).toBe(true);
            expect(surface.remove(3, 0, 1000.0)).toBe(true);
            expect(surface.getNumberOfKnots()).toBe(4);
            expect(surface.getNumberOfPoles()).toBe(6);
            expect(() => surface.remove(1, 0, 1000.0)).toThrow(IndexOutOfBoundsException);
            expect(() => surface.remove(4, 0, 1000.0)).toThrow(IndexOutOfBoundsException);
        });
    }, 120_000);

    it("MultiplicitiesAreAddedOrReached", () => {
        forEachSample([CUBIC], (direction, inU, rationalMode) => {
            const surface = new DirectionSurface(direction, inU, rationalMode);
            surface.insert(2.0, 1, false);
            expect(surface.getMultiplicity(3)).toBe(1);
            surface.insert(2.0, 1, true);
            expect(surface.getMultiplicity(3)).toBe(2);
            surface.incrementMultiplicities(2, 4, 1);
            expect(surface.getMultiplicity(2)).toBe(2);
            expect(surface.getMultiplicity(3)).toBe(3);
            expect(surface.getMultiplicity(4)).toBe(2);
            if (inU) {
                surface.increaseUMultiplicity(2, 3);
            } else {
                surface.increaseVMultiplicity(2, 3);
            }
            expect(surface.getMultiplicity(2)).toBe(3);
            surface.increaseMultiplicities(2, 4, 3);
            expect(inU ? surface.getUKnotDistribution() : surface.getVKnotDistribution()).toBe(
                BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER,
            );
            expectSameShape(new DirectionSurface(direction, inU, rationalMode), surface);
            expect(() => surface.insert(-1.0, 1)).toThrow(InvalidBSplineException);
            expect(() => surface.insert(5.0, 1)).toThrow(InvalidBSplineException);
        });
    }, 120_000);

    it("ReverseGoesThroughTheSamePoints", () => {
        forEachSample(NurbsTestReference.getNurbsTestDirections(), (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            const surface = new DirectionSurface(direction, inU, rationalMode);
            surface.reverse();
            for (const parameter of NurbsTestReference.getNurbsTestParameters(
                original.getFlatKnots(),
                direction.degree,
            )) {
                expect(
                    surface.evaluate(original.getReversed(parameter)).distance(original.evaluate(parameter)),
                    "parameter " + parameter,
                ).toBeLessThanOrEqual(TOLERANCE);
            }
            surface.reverse();
            expectSameShape(original, surface);
        });
    }, 120_000);

    it("ExchangeUVTransposesTheSurface", () => {
        const original = new SampleNurbsSurface(CUBIC, PERIODIC_CUBIC, true, false);
        const surface = new SampleNurbsSurface(CUBIC, PERIODIC_CUBIC, true, false);
        surface.exchangeUV();
        expect(surface.isUPeriodic()).toBe(true);
        expect(surface.isVPeriodic()).toBe(false);
        expect(surface.isURational()).toBe(original.isVRational());
        expect(surface.isVRational()).toBe(original.isURational());
        for (const uParameter of [0.3, 2.0, 3.9]) {
            for (const vParameter of [0.1, 2.5, 4.8]) {
                expect(
                    surface
                        .evaluatePoint(vParameter, uParameter)
                        .distance(original.evaluatePoint(uParameter, vParameter)),
                ).toBeLessThanOrEqual(TOLERANCE);
            }
        }
        surface.exchangeUV();
        expectSameShape(original, surface);
    });

    it("SegmentKeepsTheShapeOfTheInterval", () => {
        forEachSample(NurbsTestReference.getNurbsTestDirections(), (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            const first = original.getFirst();
            const length = original.getLast() - first;
            const ends: Float64Array[] = [
                Float64Array.of(0.2, 0.7),
                Float64Array.of(0.0, 0.5),
                Float64Array.of(0.5, 1.0),
                Float64Array.of(0.0, 1.0),
            ];
            for (const interval of ends) {
                const start = first + interval[0]! * length;
                const end = first + interval[1]! * length;
                const surface = new DirectionSurface(direction, inU, rationalMode);
                surface.cut(start, end);
                expect(surface.isPeriodic()).toBe(false);
                expect(Math.abs(surface.getFirst() - start)).toBeLessThanOrEqual(1e-14);
                expect(Math.abs(surface.getLast() - end)).toBeLessThanOrEqual(1e-14);
                expect(surface.getMultiplicity(1)).toBe(direction.degree + 1);
                expectSameShape(original, surface, original.getBoundsWith(start, end));
            }
        });
    }, 120_000);

    it("SegmentOfAPeriodicDirectionCanCrossTheSeam", () => {
        forEachSample([PERIODIC_CUBIC], (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            const surface = new DirectionSurface(direction, inU, rationalMode);
            expect(() => surface.cut(0.0, 5.1)).toThrow(InvalidNurbsSegmentException);
            expect(() => surface.cut(2.0, 1.0)).toThrow(InvalidNurbsSegmentException);
            expectSameShape(original, surface);

            surface.cut(3.5, 6.5);
            expect(Math.abs(surface.getLast() - surface.getFirst() - 3.0)).toBeLessThanOrEqual(1e-14);
            expectSameShape(original, surface, original.getBoundsWith(3.5, 6.5));

            const whole = new DirectionSurface(direction, inU, rationalMode);
            whole.cut(0.0, 5.0, true);
            expect(whole.isPeriodic()).toBe(true); // it is not cut
            expectSameShape(original, whole);
        });
    }, 120_000);

    it("SegmentOfAPeriodicDirectionKeepsTheParameters", () => {
        const ends: Float64Array[] = [
            Float64Array.of(1.0, 3.0),
            Float64Array.of(5.0, 7.0),
            Float64Array.of(6.0, 8.0),
            Float64Array.of(6.3, 9.1),
            Float64Array.of(7.2, 12.2),
            Float64Array.of(10.0, 15.0),
            Float64Array.of(-2.0, 1.0),
            Float64Array.of(-4.5, -2.5),
            Float64Array.of(-5.0, 0.0),
        ];
        forEachSample([PERIODIC_CUBIC], (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            for (const interval of ends) {
                for (const onlyIfNeeded of [false, true]) {
                    const surface = new DirectionSurface(direction, inU, rationalMode);
                    surface.cut(interval[0]!, interval[1]!, onlyIfNeeded);
                    expect(surface.isPeriodic()).toBe(false);
                    expect(Math.abs(surface.getFirst() - interval[0]!)).toBeLessThanOrEqual(1e-14);
                    expect(Math.abs(surface.getLast() - interval[1]!)).toBeLessThanOrEqual(1e-14);
                    expectSameShape(original, surface, original.getBoundsWith(interval[0]!, interval[1]!));
                }
            }
        });
    }, 120_000);

    it("SegmentThatStartsAtTheFirstKnotWithinTheToleranceStaysInItsPeriod", () => {
        forEachSample([PERIODIC_CUBIC], (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            for (const start of [-1e-10, 0.0, 1e-10]) {
                const surface = new DirectionSurface(direction, inU, rationalMode);
                const bounds = original.getBoundsWith(start, 2.5);
                surface.segment(bounds.uFirst, bounds.uLast, bounds.vFirst, bounds.vLast, 1e-9, 1e-9);
                expect(Math.abs(surface.getFirst() - 0.0)).toBeLessThanOrEqual(2e-10);
                expect(Math.abs(surface.getLast() - 2.5)).toBeLessThanOrEqual(2e-10);
                for (const parameter of [0.1, 1.2, 2.4]) {
                    expect(
                        surface.evaluate(parameter).distance(original.evaluate(parameter)),
                        "parameter " + parameter,
                    ).toBeLessThanOrEqual(1e-8);
                }
            }
        });
    }, 120_000);

    it("MultiplicitiesOfKnotsOutOfTheDomainAreRejected", () => {
        // the knots of the domain of the third one are the ones from 4 to 7
        for (const direction of [CUBIC, PERIODIC_CUBIC, NurbsTestReference.getNurbsTestDirections()[3]!]) {
            forEachSample([direction], (sample, inU, rationalMode) => {
                const surface = new DirectionSurface(sample, inU, rationalMode);
                const first = inU ? surface.getFirstUKnotIndex() : surface.getFirstVKnotIndex();
                const last = inU ? surface.getLastUKnotIndex() : surface.getLastVKnotIndex();
                for (const index of [-1, 0, first - 1, last + 1, last + 20]) {
                    expect(() => {
                        if (inU) {
                            surface.increaseUMultiplicity(index, 2);
                        } else {
                            surface.increaseVMultiplicity(index, 2);
                        }
                    }).toThrow(IndexOutOfBoundsException);
                    expect(() => surface.incrementMultiplicities(index, index, 1)).toThrow(IndexOutOfBoundsException);
                }
                expect(() => surface.increaseMultiplicities(first, last + 1, 2)).toThrow(IndexOutOfBoundsException);
                expect(() => surface.incrementMultiplicities(first - 1, last, 1)).toThrow(IndexOutOfBoundsException);
                expectSameShape(new DirectionSurface(sample, inU, rationalMode), surface);
                surface.increaseMultiplicities(first, last, 2);
                expect(surface.getMultiplicity(first + 1)).toBe(2);
                expectSameShape(new DirectionSurface(sample, inU, rationalMode), surface);
            });
        }
    }, 120_000);

    it("WeightsOutOfTheGridAreRejected", () => {
        for (const rational of [false, true]) {
            // 4 rows and 7 columns
            const surface = new SampleNurbsSurface(QUADRATIC, CUBIC, rational, rational);
            expect(() => surface.getWeight(4, 7)).not.toThrow();
            expect(() => surface.getWeight(0, 1)).toThrow(IndexOutOfBoundsException);
            expect(() => surface.getWeight(5, 1)).toThrow(IndexOutOfBoundsException);
            expect(() => surface.getWeight(1, 0)).toThrow(IndexOutOfBoundsException);
            expect(() => surface.getWeight(1, 8)).toThrow(IndexOutOfBoundsException);
        }
    });

    it("APeriodicDirectionCanBeOpenedAndClosedAgain", () => {
        forEachSample([PERIODIC_CUBIC], (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            const surface = new DirectionSurface(direction, inU, rationalMode);
            surface.setNotPeriodic();
            expect(surface.isPeriodic()).toBe(false);
            expectSameShape(original, surface);
            surface.setNotPeriodic();
            expectSameShape(original, surface);
            surface.setPeriodic();
            expect(surface.isPeriodic()).toBe(true);
            expect(surface.getNumberOfPoles()).toBe(original.getNumberOfPoles());
            expectSameShape(original, surface);
        });
    }, 120_000);

    it("OriginMovesToAnotherKnot", () => {
        forEachSample([PERIODIC_CUBIC], (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            for (let knotIndex = 1; knotIndex <= 6; knotIndex++) {
                const surface = new DirectionSurface(direction, inU, rationalMode);
                surface.setOrigin(knotIndex);
                expect(surface.getFirst()).toBe(knotIndex - 1.0);
                expect(surface.getNumberOfPoles()).toBe(original.getNumberOfPoles());
                expectSameShape(original, surface, original.getBoundsWith(0.0, 10.0));
            }
            const surface = new DirectionSurface(direction, inU, rationalMode);
            expect(() => surface.setOrigin(0)).toThrow(IndexOutOfBoundsException);
            expect(() => surface.setOrigin(7)).toThrow(IndexOutOfBoundsException);
            const open = new DirectionSurface(CUBIC, inU, rationalMode);
            expect(() => open.setOrigin(2)).toThrow(NoSuchElementException);
        });
    }, 120_000);

    it("KnotsChangeTheParameter", () => {
        forEachSample([CUBIC], (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            const surface = new DirectionSurface(direction, inU, rationalMode);
            surface.setKnots(NurbsTestDirection.toArrayOfDoubles([10.0, 12.0, 14.0, 16.0, 18.0]));
            for (const parameter of [0.0, 0.7, 2.2, 4.0]) {
                expect(
                    surface.evaluate(10.0 + 2.0 * parameter).distance(original.evaluate(parameter)),
                ).toBeLessThanOrEqual(TOLERANCE);
            }
            surface.setKnot(2, 13.0);
            expect(surface.getKnot(2)).toBe(13.0);
            expect(surface.getFlatKnots().getValue(5)).toBe(13.0);
            surface.setKnot(2, 11.0, 3);
            expect(surface.getKnot(2)).toBe(11.0);
            expect(surface.getMultiplicity(2)).toBe(3);

            const someKnots = new RangedArrayOfDoubles(3, 4);
            someKnots.setValue(3, 13.0);
            someKnots.setValue(4, 17.0);
            surface.setKnots(someKnots);
            expect(surface.getKnot(2)).toBe(11.0);
            expect(surface.getKnot(3)).toBe(13.0);
            expect(surface.getKnot(4)).toBe(17.0);

            expect(() => surface.setKnot(2, 13.0)).toThrow(InvalidBSplineException);
            expect(() => surface.setKnot(0, 1.0)).toThrow(IndexOutOfBoundsException);
            expect(() => surface.setKnot(6, 20.0)).toThrow(IndexOutOfBoundsException);
            expect(() => surface.setKnots(NurbsTestDirection.toArrayOfDoubles([0.0, 1.0, 1.0, 3.0, 4.0]))).toThrow(
                InvalidBSplineException,
            );
            expect(() =>
                surface.setKnots(NurbsTestDirection.toArrayOfDoubles([10.0, 12.0, 14.0, 16.0, 18.0, 20.0])),
            ).toThrow(IndexOutOfBoundsException);
            someKnots.setValue(3, 11.0); // the one of the knot 2
            expect(() => surface.setKnots(someKnots)).toThrow(InvalidBSplineException);
            expect(surface.getKnot(3)).toBe(13.0);
        });
    }, 120_000);

    it("KnotsThatDecreaseAreRejected", () => {
        const surface = new SampleNurbsSurface(CUBIC, CUBIC, false, false);
        expect(() => surface.setUKnots(NurbsTestDirection.toArrayOfDoubles([0.0, 2.0, 1.0, 3.0, 4.0]))).toThrow(
            InvalidBSplineException,
        );
        expect(() => surface.setVKnots(NurbsTestDirection.toArrayOfDoubles([4.0, 3.0, 2.0, 1.0, 0.0]))).toThrow(
            InvalidBSplineException,
        );
    });

    it("PolesAndWeightsOfAPoint", () => {
        const surface = new SampleNurbsSurface(QUADRATIC, CUBIC, false, false);
        expect(surface.getWeights()).toBeNull();
        surface.setPole(2, 3, new Vector3Dd(1.0, 2.0, 3.0), 4.0);
        expect(surface.getPole(2, 3).z()).toBe(3.0);
        expect(surface.getWeight(2, 3)).toBe(4.0);
        expect(surface.getWeight(3, 2)).toBe(1.0);
        expect(surface.isURational()).toBe(true);
        expect(surface.isVRational()).toBe(true);
        expect(
            surface.evaluatePoint(0.6, 1.3).distance(NurbsTestReference.surfaceDerivative(surface, 0.6, 1.3, 0, 0)),
        ).toBeLessThanOrEqual(TOLERANCE);
        surface.setWeight(2, 3, 1.0);
        expect(surface.isURational()).toBe(false);
        expect(surface.isVRational()).toBe(false);

        expect(() => surface.setWeight(0, 1, 2.0)).toThrow(IndexOutOfBoundsException);
        expect(() => surface.setWeight(1, 8, 2.0)).toThrow(IndexOutOfBoundsException);
        expect(() => surface.setWeight(1, 1, 0.0)).toThrow(InvalidBSplineException);
        expect(() => surface.setWeight(1, 1, -1.0)).toThrow(InvalidBSplineException);
    });

    it("SetPoleOutOfTheGridIsRejected", () => {
        const surface = new SampleNurbsSurface(QUADRATIC, CUBIC, false, false);
        expect(() => surface.setPole(1, 8, new Vector3Dd(0.0, 0.0, 0.0))).toThrow(IndexOutOfBoundsException);
        expect(() => surface.setPole(2, 0, new Vector3Dd(0.0, 0.0, 0.0))).toThrow(IndexOutOfBoundsException);
    });

    it("RowsAndColumnsOfPolesAndWeights", () => {
        const surface = new SampleNurbsSurface(QUADRATIC, CUBIC, false, false); // 4 rows and 7 columns
        const row = RangedArray.filled(1, 7, new Vector3Dd(1.0, 1.0, 1.0));
        const column = RangedArray.filled(2, 3, new Vector3Dd(2.0, 2.0, 2.0));
        surface.setPoleRow(1, row, RangedArrayOfDoubles.filled(1, 7, 2.0));
        expect(surface.getPole(1, 7).x()).toBe(1.0);
        expect(surface.getWeight(1, 7)).toBe(2.0);
        expect(surface.isURational()).toBe(false); // all the weights of each row are equal
        expect(surface.isVRational()).toBe(true);
        const kept = surface.getPole(4, 5);
        surface.setPoleColumn(5, column, RangedArrayOfDoubles.filled(2, 3, 3.0));
        expect(surface.getPole(1, 5).x()).toBe(1.0);
        expect(surface.getPole(2, 5).x()).toBe(2.0);
        expect(surface.getPole(3, 5).x()).toBe(2.0);
        expect(surface.getPole(4, 5).distance(kept)).toBe(0.0);
        expect(surface.getWeight(3, 5)).toBe(3.0);
        expect(surface.isURational()).toBe(true);

        expect(() => surface.setPoleRow(0, row)).toThrow(IndexOutOfBoundsException);
        expect(() => surface.setPoleRow(5, row)).toThrow(IndexOutOfBoundsException);
        expect(() => surface.setPoleColumn(8, column)).toThrow(IndexOutOfBoundsException);
        expect(() => surface.setPoleColumn(1, row)).toThrow(InvalidBSplineException); // longer than a column
        expect(() => surface.setWeightRow(1, RangedArrayOfDoubles.filled(1, 7, 0.0))).toThrow(InvalidBSplineException);
        expect(() => surface.setWeightColumn(0, RangedArrayOfDoubles.filled(1, 4, 2.0))).toThrow(
            IndexOutOfBoundsException,
        );
    });

    it("ConstructorsRejectDataThatDoNotMatch", () => {
        const sample = new SampleNurbsSurface(QUADRATIC, CUBIC, false, false);
        const weights = RangedArray2DOfDoubles.filled(1, 4, 1, 7, 2.0);
        expect(() => build(sample.getPoles(), weights)).not.toThrow();
        expect(() => build(sample.getPoles(), RangedArray2DOfDoubles.filled(1, 3, 1, 7, 2.0))).toThrow(
            InvalidBSplineException,
        );
        expect(() => build(sample.getPoles(), RangedArray2DOfDoubles.filled(1, 4, 1, 6, 2.0))).toThrow(
            InvalidBSplineException,
        );
        weights.setValue(4, 7, 0.0);
        expect(() => build(sample.getPoles(), weights)).toThrow(InvalidBSplineException);
        const origin = new Vector3Dd(0.0, 0.0, 0.0);
        weights.setValue(4, 7, 2.0);
        expect(() => build(RangedArray2D.filled(1, 5, 1, 7, origin), weights)).toThrow(InvalidBSplineException);
        expect(() => build(RangedArray2D.filled(1, 4, 1, 8, origin), weights)).toThrow(InvalidBSplineException);
    });

    it("TransformMovesEveryPoint", () => {
        const matrix = new Matrix4x4d().translation(1.0, -2.0, 3.0).multiply(new Matrix4x4d().scale(2.0, 3.0, -1.0));
        forEachSample(NurbsTestReference.getNurbsTestDirections(), (direction, inU, rationalMode) => {
            const original = new DirectionSurface(direction, inU, rationalMode);
            const surface = new DirectionSurface(direction, inU, rationalMode);
            surface.transform(matrix);
            for (const parameter of NurbsTestReference.getNurbsTestParameters(
                original.getFlatKnots(),
                direction.degree,
            )) {
                expect(
                    surface.evaluate(parameter).distance(matrix.multiply(original.evaluate(parameter))),
                    "parameter " + parameter,
                ).toBeLessThanOrEqual(TOLERANCE);
            }
        });
    }, 120_000);

    it("ACopyIsIndependent", () => {
        forEachSample([CUBIC], (direction, inU, rationalMode) => {
            const surface = new DirectionSurface(direction, inU, rationalMode);
            const copy = surface.copy();
            surface.setPole(1, 1, new Vector3Dd(50.0, 50.0, 50.0), 9.0);
            surface.increaseDegree(5, 5);
            expectSameShape(new DirectionSurface(direction, inU, rationalMode), copy);
        });
    }, 120_000);
});
