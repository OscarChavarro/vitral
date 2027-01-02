import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { PolyhedralBoundedSolidTestFixtures } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTestFixtures.js";
import { PolyhedralBoundedSolidVolumeOracle } from "./PolyhedralBoundedSolidVolumeOracle.js";
import { Prism } from "vsdk/toolkit/environment/geometry/volume/Prism.js";
import { SolidOperationFailedException } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";

/**
Set operations on operands which need a previous repair, or are empty.
*/
function expectVolume(expected: number, a: PolyhedralBoundedSolid, b: PolyhedralBoundedSolid, operation: number): void {
    const result = PolyhedralBoundedSolidModeler.setOp(a, b, operation, false, true, true);
    expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(result) - expected)).toBeLessThanOrEqual(1e-9);
}

describe("SetOpUnusualOperandsTest", () => {
    it("given_anOperandWithARepeatedVertex_when_operated_then_itIsWelded", () => {
        // 1. Arrange
        // An edge without length on a corner of the first box
        const a = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const b = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.5, 0.25, 0.125);
        const he = a.getPolygonsList().get(2)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge();
        PolyhedralBoundedSolidEulerOperators.lmev(
            a,
            he,
            he,
            a.getMaxVertexId() + 1,
            he!.getStartingVertex().getPosition(),
        );
        const common = 0.5 * 0.75 * 0.875;

        // Action / Assert
        expectVolume(common, a, b, PolyhedralBoundedSolidModeler.INTERSECTION);
        expectVolume(2 - common, a, b, PolyhedralBoundedSolidModeler.UNION);
        expectVolume(1 - common, a, b, PolyhedralBoundedSolidModeler.SUBTRACT);
        expect(a.getVerticesList().size()).toBe(9);
    });

    it("given_anEmptyOperand_when_operated_then_itIsTheEmptySet", () => {
        // 1. Arrange
        const box = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 2.0, 3.0, 0.0, 0.0, 0.0);
        const empty = new PolyhedralBoundedSolid();

        // Action / Assert
        expectVolume(6, box, empty, PolyhedralBoundedSolidModeler.UNION);
        expectVolume(6, empty, box, PolyhedralBoundedSolidModeler.UNION);
        expectVolume(0, empty, empty, PolyhedralBoundedSolidModeler.UNION);
        expectVolume(0, box, empty, PolyhedralBoundedSolidModeler.INTERSECTION);
        expectVolume(0, empty, box, PolyhedralBoundedSolidModeler.INTERSECTION);
        expectVolume(6, box, empty, PolyhedralBoundedSolidModeler.SUBTRACT);
        expectVolume(0, empty, box, PolyhedralBoundedSolidModeler.SUBTRACT);
    });

    // A square prism whose corner (1, 1) is cut by a face narrower than the
    // tolerance: its two vertices are one for the operation
    it("given_anOperandWithAFaceTooNarrow_when_operated_then_itsVerticesAreWelded", () => {
        // 1. Arrange
        const cut = 1e-11;
        const base = new ArrayList<Vector2Dd>();
        base.add(new Vector2Dd(0, 0));
        base.add(new Vector2Dd(1, 0));
        base.add(new Vector2Dd(1, 1 - cut));
        base.add(new Vector2Dd(1 - cut, 1));
        base.add(new Vector2Dd(0, 1));
        const prism = new Prism(base, 2);
        const a = prism.exportToPolyhedralBoundedSolid();
        const b = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 3.0, 9.0, 1.0, 0.5, 0.0);

        // Action
        const result = PolyhedralBoundedSolidModeler.setOp(
            a,
            b,
            PolyhedralBoundedSolidModeler.INTERSECTION,
            false,
            true,
            true,
        );

        // Assert
        expect(a.getVerticesList().size()).toBe(10);
        expect(result.getVerticesList().size()).toBe(8);
        expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(result) - 1)).toBeLessThanOrEqual(1e-9);
    });

    it("given_crossingBoxes_when_theOperationIsUnknown_then_isRejected", () => {
        // 1. Arrange
        const a = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const b = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.5, 0.25, 0.125);

        // Action / Assert
        expect(() => PolyhedralBoundedSolidModeler.setOp(a, b, 99)).toThrow(SolidOperationFailedException);
    });
});
