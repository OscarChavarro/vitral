import { describe, expect, it } from "vitest";
import type { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidTestFixtures } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTestFixtures.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { PolyhedralBoundedSolidVolumeOracle } from "./PolyhedralBoundedSolidVolumeOracle.js";
import { _PolyhedralBoundedSolidOperator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.js";

/**
The services that the splitter and the set operations share.
*/

// TypeScript port note: `movefac` and `cleanup` are protected, and there is no access by package
class OperatorAccess extends _PolyhedralBoundedSolidOperator {
    static override movefac(face: _PolyhedralBoundedSolidFace, solid: PolyhedralBoundedSolid): void {
        _PolyhedralBoundedSolidOperator.movefac(face, solid);
    }
    static override cleanup(solid: PolyhedralBoundedSolid): void {
        _PolyhedralBoundedSolidOperator.cleanup(solid);
    }
}

describe("_PolyhedralBoundedSolidOperatorTest", () => {
    // movefac moves the face and the ones that it reaches; cleanup lists their
    // edges and vertices
    it("given_aFaceOfABox_when_moved_then_theWholeShellIsInTheOtherSolid", () => {
        // 1. Arrange
        const source = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 2, 3, 0, 0, 0);
        const target = new PolyhedralBoundedSolid();

        // Action
        OperatorAccess.movefac(source.getPolygonsList().get(0)!, target);
        OperatorAccess.cleanup(target);

        // Assert
        expect(source.getPolygonsList().size()).toBe(0);
        expect(target.getPolygonsList().size()).toBe(6);
        expect(target.getEdgesList().size()).toBe(12);
        expect(target.getVerticesList().size()).toBe(8);
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(target)).toBe(true);
        expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(target) - 6)).toBeLessThanOrEqual(1e-9);
    });

    it("given_aDamagedFace_when_moved_then_itStaysInItsSolid", () => {
        // 1. Arrange
        const source = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 2, 3, 0, 0, 0);
        const target = new PolyhedralBoundedSolid();
        const face = source.getPolygonsList().get(0);
        const loop = face!.getBoundariesList().get(0);
        const start = loop!.getBoundaryStartHalfEdge();
        const edge = start!.getParentEdge();

        // Action
        OperatorAccess.movefac(null as never, target);
        loop!.setBoundaryStartHalfEdge(null);
        OperatorAccess.movefac(face!, target);
        loop!.setBoundaryStartHalfEdge(start);
        start!.setParentEdge(null);
        OperatorAccess.movefac(face!, target);
        start!.setParentEdge(edge);

        // Assert
        expect(target.getPolygonsList().size()).toBe(0);
        expect(source.getPolygonsList().size()).toBe(6);
        expect(face!.getParentSolid()).toBe(source);
    });
});
