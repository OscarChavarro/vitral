import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "java/lang/IndexOutOfBoundsException.js";
import { NoSuchElementException } from "java/util/NoSuchElementException.js";
import { RangedArray } from "vsdk/toolkit/common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";
import { NurbsCurve } from "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.js";
import { _NurbsCurveData } from "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.js";
import { _NurbsCurveEvaluation } from "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveEvaluation.js";
import { _NurbsCurveModification } from "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveModification.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { InvalidBSplineException } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";

/** Parabola through (0, 0, 0), (1, 1, 0) and (2, 0, 0). */
function parabola(): _NurbsCurveData {
    const poles = new RangedArray<Vector3Dd>(1, 3);
    poles.setValue(1, new Vector3Dd(0.0, 0.0, 0.0));
    poles.setValue(2, new Vector3Dd(1.0, 2.0, 0.0));
    poles.setValue(3, new Vector3Dd(2.0, 0.0, 0.0));
    const knots = new RangedArrayOfDoubles(1, 2);
    knots.setValue(1, 0.0);
    knots.setValue(2, 1.0);
    return new _NurbsCurveData(poles, knots, RangedArrayOfInts.filled(1, 2, 3), 2, false);
}

describe("NurbsCurveDataTest", () => {
    it("NumberOfPolesIsTheOneOfTheBasis", () => {
        const knots = new RangedArrayOfDoubles(1, 2);
        knots.setValue(1, 0.0);
        knots.setValue(2, 1.0);
        const poles = RangedArray.filled(1, 4, new Vector3Dd(0.0, 0.0, 0.0));
        expect(() => new _NurbsCurveData(poles, knots, RangedArrayOfInts.filled(1, 2, 3), 2, false)).toThrow(
            InvalidBSplineException,
        );
    });

    it("WeightsMakeTheCurveRational", () => {
        const data = parabola();
        expect(data.isRational()).toBe(false);
        expect(data.getWeights()).toBeNull();

        data.setWeight(2, 3.0);
        expect(data.isRational()).toBe(true);
        const copy = new _NurbsCurveData(data);
        expect(copy.getWeightsArray().getValue(2)).toBe(3.0);
        // (0.5 * 3 * 2) / (0.25 + 0.5 * 3 + 0.25)
        expect(_NurbsCurveEvaluation.evaluatePoint(copy, 0.5).y()).toBe(1.5);

        data.setWeight(2, 1.0);
        expect(data.isRational()).toBe(false);
        expect(data.getWeightsArray().getValue(2)).toBe(1.0);
        expect(_NurbsCurveEvaluation.evaluatePoint(data, 0.5).y()).toBe(1.0);
    });

    it("ModificationKeepsTheShape", () => {
        const data = parabola();
        const before = _NurbsCurveEvaluation.evaluatePoint(data, 0.3);
        expect(_NurbsCurveModification.increaseDegree(data, 2)).toBe(false);
        expect(_NurbsCurveModification.increaseDegree(data, 4)).toBe(true);
        expect(
            _NurbsCurveModification.insertKnots(
                data,
                RangedArrayOfDoubles.filled(1, 1, 0.4),
                RangedArrayOfInts.filled(1, 1, 2),
                1.0e-9,
                true,
            ),
        ).toBe(true);
        expect(data.getNumberOfPoles()).toBe(data.getBasis().getNumberOfFunctions());
        expect(_NurbsCurveEvaluation.evaluatePoint(data, 0.3).distance(before)).toBeLessThan(1.0e-14);
    });

    it("WrongArgumentsThrow", () => {
        const curve = new NurbsCurve(parabola());
        expect(() => curve.getKnot(0)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.getKnot(3)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.getMultiplicity(3)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.getPole(0)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.getPole(4)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.getWeight(4)).toThrow(IndexOutOfBoundsException);
        expect(() => curve.getPeriod()).toThrow(NoSuchElementException);
        expect(() => curve.hasContinuityOrder(-1)).toThrow(IllegalArgumentException);
    });
});
