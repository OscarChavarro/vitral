import { describe, expect, it } from "vitest";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { PolyhedralBoundedSolidEulerOperators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidTopologyEditing } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";

describe("PolyhedralBoundedSolidTopologyEditingTest", () => {
    it("given rings with a single vertex when the faces are maximized then all are removed", () => {
        // 1. Arrange
        // Three isolated vertices inside the same face
        const solid = new Box(1, 2, 3).exportToPolyhedralBoundedSolid();
        const face = solid.getPolygonsList().get(0)!;
        const start = face.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        const v = start.getStartingVertex()!.getId();
        const corner = start.getStartingVertex()!.getPosition();
        const diagonal = start.next()!.next()!.getStartingVertex()!.getPosition().subtract(corner);
        for (let i = 1; i <= 3; i++) {
            const p = corner.add(diagonal.multiply(0.25 * i));
            PolyhedralBoundedSolidEulerOperators.smev(solid, face.getId(), v, 100 + i, p);
            PolyhedralBoundedSolidEulerOperators.kemr(solid, face.getId(), face.getId(), v, 100 + i, 100 + i, v);
        }
        const ringsBefore = face.getBoundariesList().size();

        // Action
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);

        // Assert
        expect(ringsBefore).toBe(4);
        expect(face.getBoundariesList().size()).toBe(1);
        expect(solid.getVerticesList().size()).toBe(8);
        expect(solid.getEdgesList().size()).toBe(12);
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).toBe(true);
    });
});
