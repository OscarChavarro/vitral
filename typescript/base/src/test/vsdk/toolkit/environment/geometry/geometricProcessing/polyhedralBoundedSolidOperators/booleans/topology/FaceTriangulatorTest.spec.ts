import { describe, expect, it } from "vitest";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { _PolyhedralBoundedSolidFaceTriangulator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidFaceTriangulator.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import type { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { CellSolid } from "../../CellSolid.js";

/**
Division in triangles of the faces of a result whose vertices are not on one
plane. It used to cut the first corner with some area, also a reflex one,
which left a triangle upside down over the next one.
 */
describe("FaceTriangulatorTest", () => {
    /** Raises the corners of the upper side so that it is not a plane. */
    function withBentTop(cells: CellSolid): PolyhedralBoundedSolid {
        const solid = cells.toSolid(new Matrix4x4d());
        let i: number;

        for (i = 0; i < solid.getVerticesList().size(); i++) {
            const v = solid.getVerticesList().get(i)!;
            const p = v.getPosition();
            if (p.z() > 0.5) {
                v.setPosition(new Vector3Dd(p.x(), p.y(), p.z() + 0.01 * p.x() * p.y()));
            }
        }
        return solid;
    }

    function topOf(solid: PolyhedralBoundedSolid): _PolyhedralBoundedSolidFace {
        let i: number;

        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            if (face.getContainingPlane()!.getNormal().z() > 0.5) {
                return face;
            }
        }
        throw new IllegalStateException("the solid has no upper side");
    }

    /** Area of the triangles on top, seen from above; none may look down. */
    function areaOfTriangles(solid: PolyhedralBoundedSolid): number {
        let area = 0.0;
        let i: number;

        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            const corners = solid.getPolygonsList().get(i)!.getBoundariesList().get(0)!.getHalfEdgesList();
            if (corners.size() !== 3) {
                continue;
            }
            const p = corners.get(0)!.getStartingVertex().getPosition();
            const q = corners.get(1)!.getStartingVertex().getPosition();
            const r = corners.get(2)!.getStartingVertex().getPosition();
            const twice = q.subtract(p).crossProduct(r.subtract(p)).z();
            expect(twice).toBeGreaterThan(0.0);
            area += twice / 2.0;
        }
        return area;
    }

    function expectArea(solid: PolyhedralBoundedSolid, expected: number): void {
        expect(Math.abs(areaOfTriangles(solid) - expected)).toBeLessThanOrEqual(1.0e-12);
    }

    it("given_bentFaceWithAReflexCorner_when_triangulated_then_noTriangleIsUpsideDown", () => {
        // 1. Arrange
        const solid = withBentTop(CellSolid.ofBoxes(0, 0, 0, 2, 1, 1, 0, 1, 0, 1, 2, 1));

        // Action
        const added = _PolyhedralBoundedSolidFaceTriangulator.triangulate(solid, topOf(solid));

        // Assert
        expect(added).toBe(3);
        expectArea(solid, 3.0);
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).toBe(true);
    });

    it("given_bentFaceWithAHole_when_triangulated_then_theHoleStaysOpen", () => {
        // 1. Arrange
        const frame = CellSolid.ofBoxes(0, 0, 0, 3, 3, 1);
        frame.set(1, 1, 0, 2, 2, 1, false);
        const solid = withBentTop(frame);

        // Action
        const added = _PolyhedralBoundedSolidFaceTriangulator.triangulate(solid, topOf(solid));

        // Assert
        expect(added).toBe(7);
        expectArea(solid, 8.0);
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).toBe(true);
    });

    it("given_bentFaceWithTwoHoles_when_triangulated_then_bothStayOpen", () => {
        // 1. Arrange
        const grid = CellSolid.ofBoxes(0, 0, 0, 4, 4, 1);
        grid.set(1, 1, 0, 2, 2, 1, false);
        grid.set(2, 2, 0, 3, 3, 1, false);
        grid.set(1, 2, 0, 2, 3, 1, false);
        const twoHoles = CellSolid.ofBoxes(0, 0, 0, 4, 4, 1);
        twoHoles.set(1, 0, 0, 2, 1, 1, false);
        twoHoles.set(1, 2, 0, 2, 3, 1, false);

        // Action
        const oneWideHole = withBentTop(grid);
        _PolyhedralBoundedSolidFaceTriangulator.triangulate(oneWideHole, topOf(oneWideHole));
        const notchAndHole = withBentTop(twoHoles);
        _PolyhedralBoundedSolidFaceTriangulator.triangulate(notchAndHole, topOf(notchAndHole));

        // Assert
        expectArea(oneWideHole, 13.0);
        expectArea(notchAndHole, 14.0);
    });
});
