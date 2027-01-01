import { describe, expect, it } from "vitest";
import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";
import { BSplineBasis } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.js";
import { InvalidBSplineException } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { ContinuityOrder } from "vsdk/toolkit/mathCore/numerics/ContinuityOrder.js";

/** Cubic, with the knots 0, 1 and 3; the one of the middle is double. */
function cubicBasis(): BSplineBasis {
    const knots = new RangedArrayOfDoubles(1, 3);
    knots.setValue(1, 0.0);
    knots.setValue(2, 1.0);
    knots.setValue(3, 3.0);
    const multiplicities = new RangedArrayOfInts(1, 3);
    multiplicities.setValue(1, 4);
    multiplicities.setValue(2, 2);
    multiplicities.setValue(3, 4);
    return new BSplineBasis(knots, multiplicities, 3, false);
}

/** Quadratic and periodic, with the knots 0, 1, 2 and 4. */
function periodicBasis(): BSplineBasis {
    const knots = new RangedArrayOfDoubles(1, 4);
    knots.setValue(1, 0.0);
    knots.setValue(2, 1.0);
    knots.setValue(3, 2.0);
    knots.setValue(4, 4.0);
    const multiplicities = new RangedArrayOfInts(1, 4);
    multiplicities.setValue(1, 1);
    multiplicities.setValue(2, 2);
    multiplicities.setValue(3, 1);
    multiplicities.setValue(4, 1);
    return new BSplineBasis(knots, multiplicities, 2, true);
}

describe("BSplineBasisTest", () => {
    it("DerivedData", () => {
        const basis = cubicBasis();
        expect(basis.getNumberOfFunctions()).toBe(6);
        expect(basis.getFlatKnots().getLength()).toBe(10);
        expect(basis.getFirstParameter()).toBe(0.0);
        expect(basis.getLastParameter()).toBe(3.0);
        expect(basis.getContinuity()).toBe(ContinuityOrder.CONTINUITY_C1);
        expect(basis.hasContinuityOrder(1)).toBe(true);
        expect(basis.hasContinuityOrder(2)).toBe(false);
    });

    it("RejectsInvalidData", () => {
        const knots = new RangedArrayOfDoubles(1, 2);
        knots.setValue(1, 1.0);
        knots.setValue(2, 1.0);
        const multiplicities = RangedArrayOfInts.filled(1, 2, 2);
        expect(() => new BSplineBasis(knots, multiplicities, 1, false)).toThrow(InvalidBSplineException);
        knots.setValue(2, 2.0);
        expect(() => new BSplineBasis(knots, multiplicities, 0, false)).toThrow(InvalidBSplineException);
        expect(() => new BSplineBasis(knots, RangedArrayOfInts.filled(1, 3, 2), 1, false)).toThrow(
            InvalidBSplineException,
        );
        expect(() => new BSplineBasis(knots, multiplicities, 1, false)).not.toThrow();
    });

    it("LocatesKnotsAroundAParameter", () => {
        const basis = cubicBasis();
        const firstIndex = Int32Array.of(0);
        const lastIndex = Int32Array.of(0);
        basis.locate(2.0, 1.0e-9, firstIndex, lastIndex, false);
        expect(firstIndex[0]!).toBe(2);
        expect(lastIndex[0]!).toBe(3);
        basis.locate(1.0, 1.0e-9, firstIndex, lastIndex, false);
        expect(firstIndex[0]!).toBe(2);
        expect(lastIndex[0]!).toBe(2);
        basis.locate(2.0, 1.0e-9, firstIndex, lastIndex, true);
        expect(firstIndex[0]!).toBe(6);
        expect(lastIndex[0]!).toBe(7);
        basis.locate(-1.0, 1.0e-9, firstIndex, lastIndex, false);
        expect(firstIndex[0]!).toBe(0);
        expect(lastIndex[0]!).toBe(1);
    });

    it("PeriodicParameterAndOrigin", () => {
        const basis = periodicBasis();
        expect(basis.getNumberOfFunctions()).toBe(4);
        let parameter = 9.0;
        parameter = basis.normalizeParameter(parameter);
        expect(parameter).toBe(1.0);
        parameter = -1.0;
        parameter = basis.normalizeParameter(parameter);
        expect(parameter).toBe(3.0);

        expect(basis.moveOrigin(3)).toBe(4);
        expect(basis.getFirstParameter()).toBe(2.0);
        expect(basis.getLastParameter()).toBe(6.0);
        expect(basis.getKnots().getValue(3)).toBe(5.0);
        expect(basis.getMultiplicities().getValue(3)).toBe(2);
    });

    it("ChangesOfKnots", () => {
        const basis = cubicBasis();
        expect(basis.setKnot(2, 1.0)).toBe(false);
        expect(basis.setKnot(2, 2.5)).toBe(true);
        expect(() => basis.setKnot(2, 3.0)).toThrow(InvalidBSplineException);
        basis.translate(1.0);
        expect(basis.getFirstParameter()).toBe(1.0);
        expect(basis.getKnots().getValue(2)).toBe(3.5);
        basis.reverse();
        expect(basis.getFirstParameter()).toBe(1.0);
        expect(basis.getKnots().getValue(2)).toBe(1.5);
    });
});
