import { describe, expect, it } from "vitest";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { PolyhedralBoundedSolidNumericPolicy } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { BooleanContactPairs } from "./BooleanContactPairs.js";
import { CompositeShapeOracle } from "./CompositeShapeOracle.js";
import { PolyhedralBoundedSolidVolumeOracle } from "./PolyhedralBoundedSolidVolumeOracle.js";

/** Bound of the area of the faces that nearly coincide in a pair. */
const CONTACT_AREA = 4;

/**
Set operations on pairs of non-convex solids with many simultaneous contacts
(coplanar faces, edges on faces, coincident edges and vertices), which follow
the recovery paths of the classify, connect and finish stages that the pairs
in general position never need. The pairs were chosen, among random ones, by
the code that they reach.

<p>Each solid is a union of boxes minus other boxes, on an integer grid, so
its exact volume and the one of the result are known from
{@link CompositeShapeOracle}.</p>

<p>Traceability: [MANT1988] Ch. 15 (set operations), Sec. 13.3 (volume as
integral property).</p>
 */
describe("BooleanContactPairsOracleTest", () => {
    function expectNear(value: number, expected: number, tolerance: number): void {
        expect(Math.abs(value - expected)).toBeLessThanOrEqual(tolerance);
    }

    it.each(BooleanContactPairs.pairs().map((pair) => ({ name: pair.toString(), pair })))(
        "given_aPairWithManyContacts_when_operated_then_theResultIsValidAndHasTheExactVolume [$name]",
        ({ pair }) => {
            // 1. Arrange
            const shapeA = pair.shapeA();
            const shapeB = pair.shapeB();
            const solidA = shapeA.toSolid();
            const solidB = shapeB.toSolid();
            const expected = CompositeShapeOracle.volume([shapeA, shapeB], pair.operation.membership);
            // Faces closer than the tolerance are one face for the kernel, which
            // changes the volume by the area of the contact times the distance
            const tolerance = !pair.insideToleranceBand
                ? 1e-9
                : CONTACT_AREA * PolyhedralBoundedSolidNumericPolicy.forSolids(solidA, solidB).bigEpsilon();

            // Action
            const result = pair.operation.apply(solidA, solidB);

            // Assert
            expectNear(PolyhedralBoundedSolidVolumeOracle.solidVolume(solidA), shapeA.volume(), 1e-9);
            expectNear(PolyhedralBoundedSolidVolumeOracle.solidVolume(solidB), shapeB.volume(), 1e-9);
            expectNear(PolyhedralBoundedSolidVolumeOracle.solidVolume(result), expected, tolerance);
            expect(
                PolyhedralBoundedSolidModeler.isEmptyResult(result) ||
                    PolyhedralBoundedSolidValidationEngine.validateStrict(result),
            ).toBe(true);
        },
    );
});
