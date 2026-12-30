import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { _PolyhedralBoundedSolidOperator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.js";
import { _PolyhedralBoundedSolidSetIntersector } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidNumericPolicy } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { CellSolid } from "../../CellSolid.js";
import { PolyhedralBoundedSolidVolumeOracle } from "../../PolyhedralBoundedSolidVolumeOracle.js";

/** The state that Java sets through the package access of the operator. */
class OperatorState extends _PolyhedralBoundedSolidOperator {
    public static prepare(solidA: PolyhedralBoundedSolid, solidB: PolyhedralBoundedSolid): void {
        OperatorState.setNumericContext(PolyhedralBoundedSolidNumericPolicy.forSolids(solidA, solidB));
        OperatorState.setIdNamespace(null);
    }
}

/**
Contacts found by the generate stage ([MANT1988] Sec. 15.3): a vertex has
one contact at most, and both solids have the same position there.
 */
describe("SetIntersectorContactsTest", () => {
    function generate(
        a: CellSolid,
        b: CellSolid,
        displacement: number,
    ): _PolyhedralBoundedSolidSetIntersector.GenerationResult {
        const solidA = a.toSolid(new Matrix4x4d());
        const solidB = b.toSolid(
            PolyhedralBoundedSolidVolumeOracle.translation(displacement, -0.5 * displacement, 0.3 * displacement),
        );

        OperatorState.prepare(solidA, solidB);
        return _PolyhedralBoundedSolidSetIntersector.setOpGenerate(solidA, solidB, 1.0);
    }

    function assertContacts(
        found: _PolyhedralBoundedSolidSetIntersector.GenerationResult,
        vertexVertex: number,
        vertexOfAOnFace: number,
        vertexOfBOnFace: number,
    ): void {
        const vertices = new Set<unknown>();
        let i: number;

        expect(found.sonvv().size()).toBe(vertexVertex);
        expect(found.sonva().size()).toBe(vertexOfAOnFace);
        expect(found.sonvb().size()).toBe(vertexOfBOnFace);
        for (i = 0; i < found.sonvv().size(); i++) {
            const contact = found.sonvv().get(i)!;
            vertices.add(contact.getVa());
            vertices.add(contact.getVb());
            expect(contact.getVa()!.getPosition()).toEqual(contact.getVb()!.getPosition());
        }
        for (i = 0; i < found.sonva().size(); i++) {
            vertices.add(found.sonva().get(i)!.getV());
        }
        for (i = 0; i < found.sonvb().size(); i++) {
            vertices.add(found.sonvb().get(i)!.getV());
        }
        expect(vertices.size).toBe(2 * vertexVertex + vertexOfAOnFace + vertexOfBOnFace);
    }

    it("given_equalCubes_when_generated_then_onlyTheirVerticesTouch", () => {
        // 1. Arrange
        const cube = CellSolid.ofBoxes(0, 0, 0, 1, 1, 1);

        // Action
        const exact = generate(cube, cube, 0.0);
        const displaced = generate(cube, cube, 1.0e-5);

        // Assert
        assertContacts(exact, 8, 0, 0);
        assertContacts(displaced, 8, 0, 0);
    });

    it("given_cubeOnTheCornerOfAnother_when_generated_then_edgesCrossOnce", () => {
        // 1. Arrange
        const below = CellSolid.ofBoxes(0, 0, 0, 2, 2, 1);
        const above = CellSolid.ofBoxes(1, 1, 1, 3, 3, 2);

        // Action
        const exact = generate(below, above, 0.0);
        const displaced = generate(below, above, 1.0e-5);

        // Assert
        // The two crossings of the edges, and a corner of each one inside
        // the face of the other
        assertContacts(exact, 2, 1, 1);
        assertContacts(displaced, 2, 1, 1);
    });

    it("given_crossedBars_when_generated_then_edgesPierceFaces", () => {
        // 1. Arrange
        const bar = CellSolid.ofBoxes(1, 1, 0, 2, 2, 4);
        const plate = CellSolid.ofBoxes(0, 0, 1, 4, 4, 2);

        // Action
        const found = generate(bar, plate, 0.0);

        // Assert
        assertContacts(found, 0, 8, 0);
    });
});
