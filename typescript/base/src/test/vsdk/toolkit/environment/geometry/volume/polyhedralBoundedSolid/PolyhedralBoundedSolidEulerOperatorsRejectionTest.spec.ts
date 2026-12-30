import { beforeEach, describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators as Operators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";

const NONE = 999;

// Euler operators with arguments which they can not use: the high level ones
// return false, and the solid stays as it was.
describe("PolyhedralBoundedSolidEulerOperatorsRejectionTest", () => {
    let solid: PolyhedralBoundedSolid;
    let face1: number;
    let face2: number;
    // The edge a-b is in the first face and c-d in the second one
    let a: number;
    let b: number;
    let c: number;
    let d: number;
    let opposite: number;

    beforeEach(() => {
        solid = new Box(1, 2, 3).exportToPolyhedralBoundedSolid();
        const faces = solid.getPolygonsList();
        const first = faces.get(0)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        const other = faces.get(1)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        face1 = faces.get(0)!.getId();
        face2 = faces.get(1)!.getId();
        a = first.getStartingVertex()!.getId();
        b = first.next()!.getStartingVertex()!.getId();
        opposite = first.next()!.next()!.getStartingVertex()!.getId();
        c = other.getStartingVertex()!.getId();
        d = other.next()!.getStartingVertex()!.getId();
    });

    function expectUnchanged(): void {
        expect(solid.getVerticesList().size()).toBe(8);
        expect(solid.getEdgesList().size()).toBe(12);
        expect(solid.getPolygonsList().size()).toBe(6);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
    }

    it("given edges of two faces when the operators need one then they return false", () => {
        // Action
        const results = [
            Operators.mef(solid, face1, face2, a, b, c, d, 100),
            Operators.kemr(solid, face1, face2, a, b, c, d),
            Operators.kfmrh(solid, face1, face1),
        ];

        // Assert
        expect(results).toEqual([false, false, false]);
        expectUnchanged();
    });

    it("given unknown faces and vertices when the operators are called then they return false", () => {
        // 1. Arrange
        const p = new Vector3Dd();

        // Action
        const results = [
            Operators.smev(solid, NONE, a, 100, p),
            Operators.smev(solid, face1, NONE, 100, p),
            Operators.mev(solid, face1, face2, a, b, NONE, 100, p),
            Operators.smef(solid, NONE, a, b, 100),
            Operators.smef(solid, face1, a, NONE, 100),
            Operators.mef(solid, face1, face1, a, NONE, a, b, 100),
            Operators.kemr(solid, NONE, face1, a, b, b, a),
            Operators.kfmrh(solid, face1, NONE),
        ];

        // Assert
        expect(results.every((result) => !result)).toBe(true);
        expectUnchanged();
    });

    it("given a valid split when called then it returns true", () => {
        // Action
        const split = Operators.smef(solid, face1, a, opposite, 100);

        // Assert
        expect(split).toBe(true);
        expect(solid.getPolygonsList().size()).toBe(7);
    });
});
