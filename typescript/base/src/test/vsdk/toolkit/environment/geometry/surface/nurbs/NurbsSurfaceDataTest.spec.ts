import { describe, expect, it } from "vitest";
import { IndexOutOfBoundsException } from "java/lang/IndexOutOfBoundsException.js";
import { NoSuchElementException } from "java/util/NoSuchElementException.js";
import { RangedArray2D } from "vsdk/toolkit/common/dataStructures/RangedArray2D.js";
import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";
import { _NurbsCurveEvaluation } from "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveEvaluation.js";
import { NurbsSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.js";
import { _NurbsSurfaceData } from "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceData.js";
import { _NurbsSurfaceEvaluation } from "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceEvaluation.js";
import { _NurbsSurfaceModification } from "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceModification.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

/** Quadratic in u, linear in v, with the pole (2, 2) higher than the others. */
function patch(): _NurbsSurfaceData {
    const poles = new RangedArray2D<Vector3Dd>(1, 3, 1, 2);
    for (let row = 1; row <= 3; row++) {
        for (let column = 1; column <= 2; column++) {
            poles.setValue(row, column, new Vector3Dd(row, column, row === 2 && column === 2 ? 2.0 : 0.0));
        }
    }
    const knots = new RangedArrayOfDoubles(1, 2);
    knots.setValue(1, 0.0);
    knots.setValue(2, 1.0);
    return new _NurbsSurfaceData(
        poles,
        knots,
        knots,
        RangedArrayOfInts.filled(1, 2, 3),
        RangedArrayOfInts.filled(1, 2, 2),
        2,
        1,
        false,
        false,
    );
}

describe("NurbsSurfaceDataTest", () => {
    it("WeightsMakeEachDirectionRational", () => {
        const data = patch();
        expect(data.isRational()).toBe(false);
        data.setWeightLine(true, 2, RangedArrayOfDoubles.filled(1, 2, 3.0));
        expect(data.isURational()).toBe(false);
        expect(data.isVRational()).toBe(true);
        data.exchangeUV();
        expect(data.isURational()).toBe(true);
        expect(data.isVRational()).toBe(false);
        expect(data.getUBasis().getDegree()).toBe(1);
        expect(data.getWeightsArray().getValue(1, 2)).toBe(3.0);
    });

    it("IsoCurvesAreInTheSurface", () => {
        const data = patch();
        const point = _NurbsSurfaceEvaluation.evaluatePoint(data, 0.25, 0.5);
        const curveAtU = _NurbsSurfaceEvaluation.extractIsoparametricCurve(data, true, 0.25, true);
        const curveAtV = _NurbsSurfaceEvaluation.extractIsoparametricCurve(data, false, 0.5, true);
        expect(_NurbsCurveEvaluation.evaluatePoint(curveAtU, 0.5).distance(point)).toBeLessThan(1.0e-15);
        expect(_NurbsCurveEvaluation.evaluatePoint(curveAtV, 0.25).distance(point)).toBeLessThan(1.0e-15);
    });

    it("SegmentKeepsTheShape", () => {
        const data = patch();
        const before = _NurbsSurfaceEvaluation.evaluatePoint(data, 0.3, 0.6);
        _NurbsSurfaceModification.segment(
            data,
            new _NurbsSurfaceModification.Interval(0.2, 0.5, 1.0e-9, true),
            new _NurbsSurfaceModification.Interval(0.5, 0.9, 1.0e-9, true),
        );
        expect(data.getUBasis().getFirstParameter()).toBe(0.2);
        expect(data.getVBasis().getLastParameter()).toBe(0.9);
        expect(data.getNumberOfUPoles()).toBe(3);
        expect(_NurbsSurfaceEvaluation.evaluatePoint(data, 0.3, 0.6).distance(before)).toBeLessThan(1.0e-15);
    });

    it("WrongArgumentsThrow", () => {
        const poles = RangedArray2D.filled(1, 3, 1, 2, new Vector3Dd());
        const knots = new RangedArrayOfDoubles(1, 2);
        knots.setValue(1, 0.0);
        knots.setValue(2, 1.0);
        const surface = new NurbsSurface(
            poles,
            knots,
            knots,
            RangedArrayOfInts.filled(1, 2, 3),
            RangedArrayOfInts.filled(1, 2, 2),
            2,
            1,
        );
        expect(() => surface.getUKnot(0)).toThrow(IndexOutOfBoundsException);
        expect(() => surface.getVMultiplicity(3)).toThrow(IndexOutOfBoundsException);
        expect(() => surface.getPole(4, 1)).toThrow(IndexOutOfBoundsException);
        expect(() => surface.getPole(1, 0)).toThrow(IndexOutOfBoundsException);
        expect(() => surface.getUPeriod()).toThrow(NoSuchElementException);
        expect(() => surface.getVPeriod()).toThrow(NoSuchElementException);
    });
});
