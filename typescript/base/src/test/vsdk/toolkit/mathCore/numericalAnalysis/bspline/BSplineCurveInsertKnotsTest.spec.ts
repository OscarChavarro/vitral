import { describe, expect, it } from "vitest";
import { Double } from "java/lang/Double.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { RangedArray } from "vsdk/toolkit/common/dataStructures/RangedArray.js";
import { RangedArray2D } from "vsdk/toolkit/common/dataStructures/RangedArray2D.js";
import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { BSplineCurveAlgorithms } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.js";
import { BSplineCurveKnotModification } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.js";
import { BSplineKnotAlgorithms } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.js";
import { BSplineSurfaceKnotModification } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceKnotModification.js";
import { NurbsTestDirection } from "../../../environment/geometry/NurbsTestDirection.js";

const THE_DEGREE = 3;

const THE_PI = 3.141592653589793;

const THE_TOLERANCE = 8.881784197001252e-16;

/** The middle knot is one ulp below PI, as in the failing insertion. */
function setInsertionKnots(knots: RangedArrayOfDoubles, multiplicities: RangedArrayOfInts, periodic: boolean): void {
    for (let offset = 0; offset < knots.size(); offset++) {
        knots.setAt(offset, (2.0 * THE_PI * offset) / 22);
        multiplicities.setAt(offset, 1);
    }
    knots.setAt(11, JavaMath.nextAfter(THE_PI, 0.0));
    knots.setAt(22, 2.0 * THE_PI);
    if (!periodic) {
        multiplicities.setAt(0, THE_DEGREE + 1);
        multiplicities.setAt(22, THE_DEGREE + 1);
    }
}

/** Checks the raw 2D interface, including the output arrays used by the curve wrappers. */
function checkInsertion(
    insertedKnots: RangedArrayOfDoubles,
    insertedMultiplicities: RangedArrayOfInts | null,
    addMultiplicities: boolean,
    periodic: boolean,
    expectedKnots: number,
    expectedPoles: number,
): void {
    const knots = new RangedArrayOfDoubles(1, 23);
    const multiplicities = new RangedArrayOfInts(1, 23);
    setInsertionKnots(knots, multiplicities, periodic);
    const oldNumberOfPoles = BSplineKnotAlgorithms.getNumberOfPoles(THE_DEGREE, periodic, multiplicities);
    const poles = new RangedArrayOfDoubles(1, 2 * oldNumberOfPoles);
    for (let index = poles.getLower(); index <= poles.getUpper(); index++) {
        poles.setValue(index, index);
    }

    const poleCount = Int32Array.of(0);
    const knotCount = Int32Array.of(0);
    expect(
        BSplineCurveKnotModification.prepareInsertKnots(
            THE_DEGREE,
            periodic,
            knots,
            multiplicities,
            insertedKnots,
            insertedMultiplicities,
            poleCount,
            knotCount,
            THE_TOLERANCE,
            addMultiplicities,
        ),
    ).toBe(true);
    const numberOfPoles = poleCount[0]!;
    const numberOfKnots = knotCount[0]!;
    expect(numberOfKnots).toBe(expectedKnots);
    expect(numberOfPoles).toBe(expectedPoles);

    // Keep guard elements outside the declared result bounds. Unchecked writes in
    // a build without precondition checks remain inside this storage and fail the assertions.
    const knotStorage = new RangedArrayOfDoubles(1, numberOfKnots + THE_DEGREE + 1);
    const multiplicityStorage = new RangedArrayOfInts(1, knotStorage.getLength());
    const poleStorage = new RangedArrayOfDoubles(1, 2 * numberOfPoles + 2 * (THE_DEGREE + 1));
    knotStorage.init(Number.NaN);
    multiplicityStorage.init(-1);
    poleStorage.init(Number.NaN);
    const newKnots = new RangedArrayOfDoubles(knotStorage.getData(), knotStorage.getPosition(1), 1, numberOfKnots);
    const newMultiplicities = new RangedArrayOfInts(
        multiplicityStorage.getData(),
        multiplicityStorage.getPosition(1),
        1,
        numberOfKnots,
    );
    const newPoles = new RangedArrayOfDoubles(poleStorage.getData(), poleStorage.getPosition(1), 1, 2 * numberOfPoles);
    BSplineCurveKnotModification.insertKnots(
        THE_DEGREE,
        periodic,
        2,
        poles,
        knots,
        multiplicities,
        insertedKnots,
        insertedMultiplicities,
        newPoles,
        newKnots,
        newMultiplicities,
        THE_TOLERANCE,
        addMultiplicities,
    );

    let writtenKnots = 0;
    for (let index = knotStorage.getLower(); index <= knotStorage.getUpper(); index++) {
        if (Number.isFinite(knotStorage.getValue(index))) {
            writtenKnots++;
        }
        if (index > numberOfKnots) {
            expect(knotStorage.getValue(index)).toBeNaN();
            expect(multiplicityStorage.getValue(index)).toBe(-1);
        }
    }
    expect(writtenKnots).toBe(numberOfKnots);
    for (let index = newKnots.getLower(); index <= newKnots.getUpper(); index++) {
        expect(Number.isFinite(newKnots.getValue(index))).toBe(true);
        expect(newMultiplicities.getValue(index)).toBeGreaterThan(0);
        if (index > newKnots.getLower()) {
            expect(newKnots.getValue(index)).toBeGreaterThan(newKnots.getValue(index - 1));
        }
    }
    expect(BSplineKnotAlgorithms.getNumberOfPoles(THE_DEGREE, periodic, newMultiplicities)).toBe(numberOfPoles);
    for (let index = poleStorage.getLower(); index <= poleStorage.getUpper(); index++) {
        if (index <= newPoles.getUpper()) {
            expect(Number.isFinite(poleStorage.getValue(index))).toBe(true);
        } else {
            expect(poleStorage.getValue(index)).toBeNaN();
        }
    }

    const oldPoints = new RangedArray<Vector2Dd>(1, oldNumberOfPoles);
    const newPoints = new RangedArray<Vector2Dd>(1, numberOfPoles);
    for (let index = 1; index <= oldNumberOfPoles; index++) {
        oldPoints.setValue(index, new Vector2Dd(poles.getValue(2 * index - 1), poles.getValue(2 * index)));
    }
    for (let index = 1; index <= numberOfPoles; index++) {
        newPoints.setValue(index, new Vector2Dd(newPoles.getValue(2 * index - 1), newPoles.getValue(2 * index)));
    }

    // The poles are at most 50. This allows roundoff from cubic insertion and
    // evaluation while detecting changed geometry or wrapped pole writes.
    for (let sample = 0; sample <= 64; sample++) {
        const parameter = (2.0 * THE_PI * sample) / 64;
        const oldPoint = computePoint(parameter, periodic, oldPoints, knots, multiplicities);
        const newPoint = computePoint(parameter, periodic, newPoints, newKnots, newMultiplicities);
        expect(Math.abs(Vector2Dd.distance(oldPoint, newPoint) - 0.0), "U=" + parameter).toBeLessThanOrEqual(1.0e-11);
    }
    for (let index = insertedKnots.getLower(); index <= insertedKnots.getUpper(); index++) {
        const parameter = insertedKnots.getValue(index);
        const oldPoint = computePoint(parameter, periodic, oldPoints, knots, multiplicities);
        const newPoint = computePoint(parameter, periodic, newPoints, newKnots, newMultiplicities);
        expect(Math.abs(Vector2Dd.distance(oldPoint, newPoint) - 0.0)).toBeLessThanOrEqual(1.0e-11);
    }
}

function computePoint<Point extends Vector2Dd | Vector3Dd>(
    parameter: number,
    periodic: boolean,
    poles: RangedArray<Point>,
    knots: RangedArrayOfDoubles,
    multiplicities: RangedArrayOfInts,
): Point {
    return BSplineCurveAlgorithms.computePoint(parameter, 0, THE_DEGREE, periodic, poles, null, knots, multiplicities);
}

describe("BSplineCurveInsertKnotsTest", () => {
    it("InsertKnots_NontransitiveTolerance_CountsAndGeometry", () => {
        const insertedKnots = new RangedArrayOfDoubles(1, 2);
        const insertedMultiplicities = new RangedArrayOfInts(1, 2);
        insertedKnots.setValue(1, THE_PI);
        insertedKnots.setValue(2, 3.141592653589794);
        insertedMultiplicities.init(THE_DEGREE);
        checkInsertion(insertedKnots, insertedMultiplicities, false, false, 23, 27);
    });

    it("InsertKnots_SecondKnotUlpScan_CountsAndGeometry", () => {
        const insertedKnots = new RangedArrayOfDoubles(-1, 0);
        const insertedMultiplicities = new RangedArrayOfInts(-1, 0);
        insertedKnots.init(THE_PI);
        insertedMultiplicities.init(THE_DEGREE);
        for (let offset = 0; offset <= 8; offset++) {
            for (const isPeriodic of [false, true]) {
                for (const addMultiplicities of [false, true]) {
                    const numberOfKnots = offset <= 2 ? 23 : 24;
                    const numberOfPoles = (isPeriodic ? 24 : 27) + (offset <= 2 ? 0 : 3);
                    checkInsertion(
                        insertedKnots,
                        insertedMultiplicities,
                        addMultiplicities,
                        isPeriodic,
                        numberOfKnots,
                        numberOfPoles,
                    );
                }
            }
            insertedKnots.setValue(0, JavaMath.nextAfter(insertedKnots.getValue(0), Double.POSITIVE_INFINITY));
        }
    });

    it("InsertKnots_GroupMultiplicities_MaximumAndSum", () => {
        const insertedKnots = new RangedArrayOfDoubles(1, 2);
        const insertedMultiplicities = new RangedArrayOfInts(1, 2);
        insertedKnots.setValue(1, THE_PI);
        insertedKnots.setValue(2, 3.141592653589794);
        insertedMultiplicities.setValue(1, 1);
        insertedMultiplicities.setValue(2, THE_DEGREE);
        checkInsertion(insertedKnots, insertedMultiplicities, false, false, 23, 27);
        checkInsertion(insertedKnots, insertedMultiplicities, true, false, 23, 27);
        checkInsertion(insertedKnots, null, false, false, 23, 25);
        checkInsertion(insertedKnots, null, true, false, 23, 27);
        insertedMultiplicities.setValue(1, -1);
        insertedMultiplicities.setValue(2, 0);
        checkInsertion(insertedKnots, insertedMultiplicities, true, false, 23, 25);
        insertedKnots.setValue(2, THE_PI + 0.1);
        insertedMultiplicities.init(THE_DEGREE);
        checkInsertion(insertedKnots, insertedMultiplicities, false, false, 24, 30);
    });

    it("InsertKnots_PeriodicEndpoints_CountOnce", () => {
        const insertedKnots = new RangedArrayOfDoubles(1, 2);
        const insertedMultiplicities = new RangedArrayOfInts(1, 2);
        insertedKnots.setValue(1, 0.0);
        insertedKnots.setValue(2, 2.0 * THE_PI);
        insertedMultiplicities.init(THE_DEGREE);
        checkInsertion(insertedKnots, insertedMultiplicities, false, true, 23, 24);
        insertedMultiplicities.init(1);
        checkInsertion(insertedKnots, insertedMultiplicities, true, true, 23, 23);
    });

    it("PrepareInsertKnots_DecreasingWithinGroup_Rejects", () => {
        const knots = new RangedArrayOfDoubles(1, 23);
        const multiplicities = new RangedArrayOfInts(1, 23);
        setInsertionKnots(knots, multiplicities, false);
        const insertedKnots = new RangedArrayOfDoubles(1, 3);
        insertedKnots.setValue(1, THE_PI);
        insertedKnots.setValue(2, JavaMath.nextAfter(THE_PI, Double.POSITIVE_INFINITY));
        insertedKnots.setValue(3, THE_PI);
        expect(
            BSplineCurveKnotModification.prepareInsertKnots(
                THE_DEGREE,
                false,
                knots,
                multiplicities,
                insertedKnots,
                null,
                new Int32Array(1),
                new Int32Array(1),
                THE_TOLERANCE,
                false,
            ),
        ).toBe(false);
    });

    it("InsertKnots_NontransitiveTolerance_BothDirections", () => {
        const knots = new RangedArrayOfDoubles(1, 23);
        const multiplicities = new RangedArrayOfInts(1, 23);
        setInsertionKnots(knots, multiplicities, false);
        const insertedKnots = new RangedArrayOfDoubles(1, 2);
        const insertedMultiplicities = new RangedArrayOfInts(1, 2);
        insertedKnots.setValue(1, THE_PI);
        insertedKnots.setValue(2, 3.141592653589794);
        insertedMultiplicities.init(THE_DEGREE);
        const poleCount = Int32Array.of(0);
        const knotCount = Int32Array.of(0);
        expect(
            BSplineCurveKnotModification.prepareInsertKnots(
                THE_DEGREE,
                false,
                knots,
                multiplicities,
                insertedKnots,
                insertedMultiplicities,
                poleCount,
                knotCount,
                THE_TOLERANCE,
                false,
            ),
        ).toBe(true);
        const numberOfPoles = poleCount[0]!;
        const numberOfKnots = knotCount[0]!;
        expect(numberOfPoles).toBe(27);
        expect(numberOfKnots).toBe(23);
        for (const isUDirection of [false, true]) {
            const poles = new RangedArray2D<Vector3Dd>(1, isUDirection ? 25 : 2, 1, isUDirection ? 2 : 25);
            const newPoles = new RangedArray2D<Vector3Dd>(
                1,
                isUDirection ? numberOfPoles : 2,
                1,
                isUDirection ? 2 : numberOfPoles,
            );
            for (let row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                for (let column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    const along = isUDirection ? row : column;
                    const across = isUDirection ? column : row;
                    poles.setValue(row, column, new Vector3Dd(2 * along - 1, 2 * along, across));
                }
            }
            const knotStorage = new RangedArrayOfDoubles(1, numberOfKnots + THE_DEGREE + 1);
            const multiplicityStorage = new RangedArrayOfInts(1, knotStorage.getLength());
            knotStorage.init(Number.NaN);
            multiplicityStorage.init(-1);
            const newKnots = new RangedArrayOfDoubles(
                knotStorage.getData(),
                knotStorage.getPosition(1),
                1,
                numberOfKnots,
            );
            const newMultiplicities = new RangedArrayOfInts(
                multiplicityStorage.getData(),
                multiplicityStorage.getPosition(1),
                1,
                numberOfKnots,
            );
            BSplineSurfaceKnotModification.insertKnots(
                isUDirection,
                THE_DEGREE,
                false,
                poles,
                null,
                knots,
                multiplicities,
                insertedKnots,
                insertedMultiplicities,
                newPoles,
                null,
                newKnots,
                newMultiplicities,
                THE_TOLERANCE,
                false,
            );
            for (let index = numberOfKnots + 1; index <= knotStorage.getUpper(); index++) {
                expect(knotStorage.getValue(index)).toBeNaN();
                expect(multiplicityStorage.getValue(index)).toBe(-1);
            }
            expect(BSplineKnotAlgorithms.getNumberOfPoles(THE_DEGREE, false, newMultiplicities)).toBe(numberOfPoles);
            const oldRow = new RangedArray<Vector3Dd>(1, 25);
            const newRow = new RangedArray<Vector3Dd>(1, numberOfPoles);
            for (let across = 1; across <= 2; across++) {
                for (let index = 1; index <= 25; index++) {
                    oldRow.setValue(
                        index,
                        isUDirection ? poles.getValue(index, across) : poles.getValue(across, index),
                    );
                }
                for (let index = 1; index <= numberOfPoles; index++) {
                    newRow.setValue(
                        index,
                        isUDirection ? newPoles.getValue(index, across) : newPoles.getValue(across, index),
                    );
                }
                for (let sample = 0; sample <= 32; sample++) {
                    const parameter = (2.0 * THE_PI * sample) / 32;
                    const oldPoint = computePoint(parameter, false, oldRow, knots, multiplicities);
                    const newPoint = computePoint(parameter, false, newRow, newKnots, newMultiplicities);
                    expect(Math.abs(oldPoint.distance(newPoint) - 0.0)).toBeLessThanOrEqual(1.0e-11);
                }
            }
        }
    });

    it("PeriodicInsertionAcrossEpsilonChangeKeepsSeamMultiplicity", () => {
        const knots = NurbsTestDirection.toArrayOfDoubles([0.0, 2.0, 4.0, 6.0, 8.0]);
        const multiplicities = NurbsTestDirection.toArrayOfInts([1, 1, 1, 1, 1]);
        const insertedKnots = NurbsTestDirection.toArrayOfDoubles([1.0 - 2.220446049250313e-16, 1.0]);
        const numberOfPoles = Int32Array.of(0);
        const numberOfKnots = Int32Array.of(0);
        expect(
            BSplineCurveKnotModification.prepareInsertKnots(
                3,
                true,
                knots,
                multiplicities,
                insertedKnots,
                null,
                numberOfPoles,
                numberOfKnots,
                0.0,
                true,
            ),
        ).toBe(true);
        expect(numberOfKnots[0]!).toBe(6);
        expect(numberOfPoles[0]!).toBe(6);
        const poles = RangedArrayOfDoubles.filled(1, 4, 1.0);
        const newPoles = new RangedArrayOfDoubles(1, numberOfPoles[0]!);
        const newKnots = new RangedArrayOfDoubles(1, numberOfKnots[0]!);
        const newMultiplicities = new RangedArrayOfInts(1, numberOfKnots[0]!);
        BSplineCurveKnotModification.insertKnots(
            3,
            true,
            1,
            poles,
            knots,
            multiplicities,
            insertedKnots,
            null,
            newPoles,
            newKnots,
            newMultiplicities,
            0.0,
            true,
        );
        expect(newMultiplicities.getFirst()).toBe(1);
        expect(newMultiplicities.getValue(2)).toBe(2);
        expect(newMultiplicities.getLast()).toBe(1);
    });

    it("DegreeZeroRepeatedRequestsPreservePoleCount", () => {
        const numberOfPoles = Int32Array.of(0);
        const numberOfKnots = Int32Array.of(0);
        expect(
            BSplineCurveKnotModification.prepareInsertKnots(
                0,
                false,
                NurbsTestDirection.toArrayOfDoubles([0.0, 1.0]),
                NurbsTestDirection.toArrayOfInts([1, 1]),
                NurbsTestDirection.toArrayOfDoubles([0.5, 0.5]),
                null,
                numberOfPoles,
                numberOfKnots,
                0.0,
                false,
            ),
        ).toBe(true);
        expect(numberOfKnots[0]!).toBe(2);
        expect(numberOfPoles[0]!).toBe(1);
    });

    it("InsertKnots_DifferentLowerBounds_SamePoles", () => {
        const knots = NurbsTestDirection.toArrayOfDoubles([0.0, 1.0, 2.0]);
        const multiplicities = NurbsTestDirection.toArrayOfInts([4, 1, 4]);
        const insertedKnots = NurbsTestDirection.toArrayOfDoubles([0.5, 1.5]);
        const poles = NurbsTestDirection.toArrayOfDoubles([1.0, 4.0, 2.0, 7.0, 3.0]);
        const expectedPoles = [1.0, 2.5, 3.5, 3.3125, 5.75, 5.0, 3.0];
        for (let polesLower = 0; polesLower <= 2; polesLower++) {
            // The elements around the result detect a write in a wrong place
            const storage = new Float64Array(11).fill(-1.0);
            const newPoles = new RangedArrayOfDoubles(storage, 2, polesLower, polesLower + 6);
            BSplineCurveKnotModification.insertKnots(
                3,
                false,
                1,
                poles,
                knots,
                multiplicities,
                insertedKnots,
                null,
                newPoles,
                new RangedArrayOfDoubles(1, 5),
                new RangedArrayOfInts(1, 5),
                0.0,
                true,
            );
            for (let index = 0; index < storage.length; index++) {
                const expected = index >= 2 && index <= 8 ? expectedPoles[index - 2]! : -1.0;
                expect(
                    Math.abs(storage[index]! - expected),
                    `lower bound ${polesLower}, element ${index}`,
                ).toBeLessThanOrEqual(1e-14);
            }
        }
    });
});
