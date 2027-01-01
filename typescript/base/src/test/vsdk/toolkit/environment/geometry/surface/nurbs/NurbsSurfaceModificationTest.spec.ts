import { describe, expect, it } from "vitest";
import { RangedArray2D } from "vsdk/toolkit/common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";
import { InvalidNurbsSegmentException } from "vsdk/toolkit/environment/geometry/curve/nurbs/InvalidNurbsSegmentException.js";
import { NurbsSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { InvalidBSplineException } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";

/** Knots 0, 1, 2...: the ends have full multiplicity if the direction is not periodic. */
class Direction {
    public readonly degree: number;
    public readonly spans: number;
    public readonly periodic: boolean;
    public constructor(degree: number, spans: number, periodic: boolean) {
        this.degree = degree;
        this.spans = spans;
        this.periodic = periodic;
    }
    public getNumberOfPoles(): number {
        return this.periodic ? this.spans : this.spans + this.degree;
    }
    public getKnots(): RangedArrayOfDoubles {
        const knots = new RangedArrayOfDoubles(1, this.spans + 1);
        for (let knotIndex = 1; knotIndex <= this.spans + 1; knotIndex++) {
            knots.setValue(knotIndex, knotIndex - 1);
        }
        return knots;
    }
    public getMultiplicities(): RangedArrayOfInts {
        const multiplicities = RangedArrayOfInts.filled(1, this.spans + 1, 1);
        if (!this.periodic) {
            multiplicities.setValue(1, this.degree + 1);
            multiplicities.setValue(this.spans + 1, this.degree + 1);
        }
        return multiplicities;
    }
}

function polesOf(rows: number, columns: number): RangedArray2D<Vector3Dd> {
    const poles = new RangedArray2D<Vector3Dd>(1, rows, 1, columns);
    for (let row = 1; row <= rows; row++) {
        for (let column = 1; column <= columns; column++) {
            poles.setValue(row, column, new Vector3Dd(row, column, (row * row + 2 * column) % 5));
        }
    }
    return poles;
}

function weightsOf(rows: number, columns: number): RangedArray2DOfDoubles {
    const weights = new RangedArray2DOfDoubles(1, rows, 1, columns);
    for (let row = 1; row <= rows; row++) {
        for (let column = 1; column <= columns; column++) {
            weights.setValue(row, column, 1.0 + 0.25 * ((row + 2 * column) % 4));
        }
    }
    return weights;
}

/** Rational surface with the poles of polesOf. */
class SampleSurface extends NurbsSurface {
    public constructor(uDirection: Direction, vDirection: Direction) {
        super(
            polesOf(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles()),
            weightsOf(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles()),
            uDirection.getKnots(),
            vDirection.getKnots(),
            uDirection.getMultiplicities(),
            vDirection.getMultiplicities(),
            uDirection.degree,
            vDirection.degree,
            uDirection.periodic,
            vDirection.periodic,
        );
    }
}

function expectSameShape(expected: NurbsSurface, surface: NurbsSurface): void {
    const uFirstParameter = Float64Array.of(0.0);
    const uLastParameter = Float64Array.of(0.0);
    const vFirstParameter = Float64Array.of(0.0);
    const vLastParameter = Float64Array.of(0.0);
    expected.computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
    for (let uSample = 0; uSample <= 12; uSample++) {
        for (let vSample = 0; vSample <= 12; vSample++) {
            const uParameter = uFirstParameter[0]! + ((uLastParameter[0]! - uFirstParameter[0]!) * uSample) / 12.0;
            const vParameter = vFirstParameter[0]! + ((vLastParameter[0]! - vFirstParameter[0]!) * vSample) / 12.0;
            expect(
                surface.evaluatePoint(uParameter, vParameter).distance(expected.evaluatePoint(uParameter, vParameter)),
                "u " + uParameter + ", v " + vParameter,
            ).toBeLessThanOrEqual(1e-9);
        }
    }
}

describe("NurbsSurfaceModificationTest", () => {
    it("MovePointWithoutInfluenceOfThePolesChangesNothing", () => {
        const surface = new SampleSurface(new Direction(2, 4, false), new Direction(3, 3, false));
        const moved: Int32Array[] = [Int32Array.of(-1), Int32Array.of(-1), Int32Array.of(-1), Int32Array.of(-1)];
        // The poles 5 and 6 of u have no influence at 0.5; the ones of v have it
        surface.movePoint(
            0.5,
            0.5,
            new Vector3Dd(9.0, 9.0, 9.0),
            5,
            6,
            1,
            6,
            moved[0]!,
            moved[1]!,
            moved[2]!,
            moved[3]!,
        );
        for (const index of moved) {
            expect(index[0]!).toBe(0);
        }
        surface.movePoint(
            3.5,
            0.5,
            new Vector3Dd(9.0, 9.0, 9.0),
            1,
            6,
            5,
            6,
            moved[0]!,
            moved[1]!,
            moved[2]!,
            moved[3]!,
        );
        for (const index of moved) {
            expect(index[0]!).toBe(0);
        }
        expectSameShape(new SampleSurface(new Direction(2, 4, false), new Direction(3, 3, false)), surface);
    });

    it("MovePointReachesTheTargetInEverySpan", () => {
        const directions: Direction[] = [
            new Direction(2, 4, false),
            new Direction(2, 6, true),
            new Direction(3, 4, true),
            new Direction(3, 3, true),
            new Direction(1, 2, true),
        ];
        const target = new Vector3Dd(-3.0, 8.0, 2.0);
        for (const uDirection of directions) {
            for (const vDirection of directions) {
                for (
                    let uSpan = uDirection.periodic ? -1 : 0;
                    uSpan < uDirection.spans + (uDirection.periodic ? 1 : 0);
                    uSpan++
                ) {
                    for (
                        let vSpan = vDirection.periodic ? -1 : 0;
                        vSpan < vDirection.spans + (vDirection.periodic ? 1 : 0);
                        vSpan++
                    ) {
                        const surface = new SampleSurface(uDirection, vDirection);
                        const moved: Int32Array[] = [
                            Int32Array.of(0),
                            Int32Array.of(0),
                            Int32Array.of(0),
                            Int32Array.of(0),
                        ];
                        surface.movePoint(
                            uSpan + 0.3,
                            vSpan + 0.6,
                            target,
                            1,
                            uDirection.getNumberOfPoles(),
                            1,
                            vDirection.getNumberOfPoles(),
                            moved[0]!,
                            moved[1]!,
                            moved[2]!,
                            moved[3]!,
                        );
                        for (const index of moved) {
                            expect(index[0]!).toBeGreaterThanOrEqual(1);
                        }
                        expect(
                            surface.evaluatePoint(uSpan + 0.3, vSpan + 0.6).distance(target),
                            "degrees " +
                                uDirection.degree +
                                ", " +
                                vDirection.degree +
                                ", span " +
                                uSpan +
                                ", " +
                                vSpan,
                        ).toBeLessThanOrEqual(1e-9);
                    }
                }
            }
        }
    });

    it("IncreaseDegreeWithoutFullMultiplicityAtTheEndsKeepsTheShape", () => {
        const knots = new RangedArrayOfDoubles(1, 7);
        for (let knotIndex = 1; knotIndex <= 7; knotIndex++) {
            knots.setValue(knotIndex, knotIndex * knotIndex);
        }
        const multiplicities = RangedArrayOfInts.filled(1, 7, 1);
        const original = new NurbsSurface(polesOf(4, 5), knots, knots, multiplicities, multiplicities, 2, 1);
        const surface = new NurbsSurface(polesOf(4, 5), knots, knots, multiplicities, multiplicities, 2, 1);
        surface.increaseDegree(4, 2);
        expect(surface.getUDegree()).toBe(4);
        expect(surface.getVDegree()).toBe(2);
        expectSameShape(original, surface);
    });

    it("APeriodicDirectionNeedsKnotsForItsDegree", () => {
        expect(() => new SampleSurface(new Direction(3, 3, true), new Direction(2, 2, false))).not.toThrow();
        expect(() => new SampleSurface(new Direction(3, 2, true), new Direction(2, 2, false))).toThrow(
            InvalidBSplineException,
        );
        expect(() => new SampleSurface(new Direction(2, 2, false), new Direction(5, 1, true))).toThrow(
            InvalidBSplineException,
        );

        const surface = new SampleSurface(new Direction(3, 3, true), new Direction(2, 2, false));
        expect(surface.removeUKnot(2, 0, 1e10)).toBe(false);
        expect(surface.getNumberOfUPoles()).toBe(3);
    });

    it("SegmentThatStartsAtTheEndIsRejected", () => {
        const original = new SampleSurface(new Direction(2, 3, false), new Direction(3, 2, false));
        const surface = new SampleSurface(new Direction(2, 3, false), new Direction(3, 2, false));
        expect(() => surface.segment(3.0, 3.0, 0.0, 1.0)).toThrow(InvalidNurbsSegmentException);
        expect(() => surface.segment(0.0, 1.0, 2.0 - 1e-10, 2.0)).toThrow(InvalidNurbsSegmentException);
        expect(surface.getNumberOfUKnots()).toBe(4);
        expect(surface.getNumberOfVKnots()).toBe(3);
        expectSameShape(original, surface);
    });

    it("SegmentShorterThanTheToleranceHasPoles", () => {
        for (const periodic of [false, true]) {
            const surface = new SampleSurface(new Direction(3, 5, periodic), new Direction(2, 2, false));
            surface.segment(2.0 - 9e-9, 2.0 - 1e-9, 0.0, 1.0);
            expect(surface.getNumberOfUKnots()).toBe(2);
            expect(surface.getNumberOfUPoles()).toBe(4);
            expect(surface.getNumberOfVPoles()).toBe(3);
        }
    });

    it("CheckAndSegmentKeepsADirectionThatIsNotCut", () => {
        // The start of the period is a little before its first knot, that is at the end of the previous period
        const original = new SampleSurface(new Direction(3, 5, true), new Direction(2, 3, false));
        const surface = new SampleSurface(new Direction(3, 5, true), new Direction(2, 3, false));
        surface.checkAndSegment(-1e-10, 5.0, 1.0, 2.0);
        expect(surface.isUPeriodic()).toBe(true);
        expect(surface.getNumberOfUKnots()).toBe(6);
        expect(surface.getNumberOfUPoles()).toBe(5);
        expect(surface.getNumberOfVKnots()).toBe(2);
        for (const uParameter of [0.2, 2.5, 4.9]) {
            expect(
                surface.evaluatePoint(uParameter, 1.4).distance(original.evaluatePoint(uParameter, 1.4)),
            ).toBeLessThanOrEqual(1e-9);
        }
    });

    it("CheckAndSegmentKeepsADirectionWithoutFullMultiplicityAtItsEnds", () => {
        const uKnots = new RangedArrayOfDoubles(1, 5);
        for (let knotIndex = 1; knotIndex <= 5; knotIndex++) {
            uKnots.setValue(knotIndex, knotIndex - 1);
        }
        const vDirection = new Direction(2, 3, false);
        const original = new NurbsSurface(
            polesOf(3, 5),
            uKnots,
            vDirection.getKnots(),
            RangedArrayOfInts.filled(1, 5, 1),
            vDirection.getMultiplicities(),
            1,
            2,
        );
        const surface = new NurbsSurface(
            polesOf(3, 5),
            uKnots,
            vDirection.getKnots(),
            RangedArrayOfInts.filled(1, 5, 1),
            vDirection.getMultiplicities(),
            1,
            2,
        );
        surface.checkAndSegment(0.0, 4.0, 1.0, 2.0);
        expect(surface.getNumberOfUPoles()).toBe(3);
        expect(surface.getNumberOfVPoles()).toBe(3);
        for (const uParameter of [1.0, 1.5, 2.8]) {
            expect(
                surface.evaluatePoint(uParameter, 1.4).distance(original.evaluatePoint(uParameter, 1.4)),
            ).toBeLessThanOrEqual(1e-9);
        }
    });
});
