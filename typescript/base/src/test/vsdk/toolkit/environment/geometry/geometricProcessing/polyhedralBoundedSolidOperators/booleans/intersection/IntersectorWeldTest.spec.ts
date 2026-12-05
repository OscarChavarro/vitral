import { describe, expect, it } from "vitest";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { PolyhedralBoundedSolidGeometricValidator } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.js";
import { PolyhedralBoundedSolidNumericPolicy } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { PolyhedralBoundedSolidTestFixtures } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTestFixtures.js";

/**
The generate stage makes one vertex of each contact, so the result of an
operation has no two vertices at the same position.
*/
describe("IntersectorWeldTest", () => {
    /**
    Two overlapping boxes produce an intersection ring.  After the boolean
    operation completes, the result must have no two vertices at the same
    position (within bigEpsilon).
    */
    it("given_overlappingBoxes_when_union_then_resultHasNoCoincidentVertices", () => {
        // 1. Arrange
        const solidA = PolyhedralBoundedSolidTestFixtures.createBoxSolid(2.0, 2.0, 2.0, 0.0, 0.0, 0.0);
        const solidB = PolyhedralBoundedSolidTestFixtures.createBoxSolid(2.0, 2.0, 2.0, 1.0, 0.0, 0.0);

        const msg = new StringBuilder();

        // Action
        const result = PolyhedralBoundedSolidModeler.setOp(solidA, solidB, PolyhedralBoundedSolidModeler.UNION, false);

        // Assert
        expect(result).not.toBeNull();

        // Action
        const noCoincident = PolyhedralBoundedSolidGeometricValidator.validateNoCoincidentVertices(
            result,
            PolyhedralBoundedSolidNumericPolicy.forSolid(result),
            msg,
        );

        // Assert
        expect(noCoincident, "result must have no coincident vertices: " + msg).toBe(true);
    });

    /**
    Subtraction of an overlapping box should also leave no coincident vertices.
    */
    it("given_overlappingBoxes_when_subtract_then_resultHasNoCoincidentVertices", () => {
        // 1. Arrange
        const solidA = PolyhedralBoundedSolidTestFixtures.createBoxSolid(2.0, 2.0, 2.0, 0.0, 0.0, 0.0);
        const solidB = PolyhedralBoundedSolidTestFixtures.createBoxSolid(2.0, 2.0, 2.0, 1.0, 0.0, 0.0);

        const msg = new StringBuilder();

        // Action
        const result = PolyhedralBoundedSolidModeler.setOp(
            solidA,
            solidB,
            PolyhedralBoundedSolidModeler.SUBTRACT,
            false,
        );

        // Assert
        expect(result).not.toBeNull();

        // Action
        const noCoincident = PolyhedralBoundedSolidGeometricValidator.validateNoCoincidentVertices(
            result,
            PolyhedralBoundedSolidNumericPolicy.forSolid(result),
            msg,
        );

        // Assert
        expect(noCoincident, "result must have no coincident vertices: " + msg).toBe(true);
    });
});
