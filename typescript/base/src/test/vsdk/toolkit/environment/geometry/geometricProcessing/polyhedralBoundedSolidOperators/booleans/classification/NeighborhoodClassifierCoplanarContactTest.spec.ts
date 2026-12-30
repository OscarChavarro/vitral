import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { SimpleTestGeometryLibrary } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.js";
import { PolyhedralBoundedSolidTestFixtures } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTestFixtures.js";
import { CsgSampleCorpus } from "../../CsgSampleCorpus.js";
import { CsgSampleCorpusFixtures } from "../../CsgSampleCorpusFixtures.js";
import { PolyhedralBoundedSolidVolumeOracle } from "../../PolyhedralBoundedSolidVolumeOracle.js";

/**
Contacts of vertices with coplanar faces ([MANT1988] Ch. 15.6.1 and 15.6.2):
a vertex of one solid lies on a face of the other, or two faces overlap on
one plane. The resulting B-rep is valid and has the expected topology.

<p>Mapping to the figures of the book:</p>
<ul>
<li>Figure 15.9, pair with coplanar faces that touch: touching boxes.</li>
<li>Figure 15.10, vertex of A on an edge of the coplanar face of B: boxes
shifted half a unit.</li>
<li>Figure 15.11, partial overlap of coplanar faces: stacked blocks.</li>
<li>Figure 15.12, coplanar vertex with sectors that cross the boundary: the
L-shaped pair of Sec. 15.1.</li>
</ul>
*/
describe("NeighborhoodClassifierCoplanarContactTest", () => {
    function createBox(sx: number, sy: number, sz: number, tx: number, ty: number, tz: number): PolyhedralBoundedSolid {
        const box = new Box(new Vector3Dd(sx, sy, sz));
        const solid = box.exportToPolyhedralBoundedSolid();
        let translation = new Matrix4x4d();
        translation = translation.translation(tx, ty, tz);
        PolyhedralBoundedSolidModeler.applyTransformation(solid, translation);
        return solid;
    }

    it("given_touchingBoxes_when_runningUnion_then_resultIsOneGluedBox", () => {
        // 1. Arrange
        // Two unit cubes sharing a whole face. The regularised union is one
        // 2 x 1 x 1 box glued along the AonB- faces ([MANT1988] Eq. 15.2).
        // Until Stage D (Fable5.2Analysis.md B-04) the touching-only
        // preflight returned the two shells (Euler 4), which strict
        // validation rejects; this test used to assert that.
        const pair = PolyhedralBoundedSolidTestFixtures.createTouchingBoxPair();

        // Action
        const result = PolyhedralBoundedSolidModeler.setOp(
            pair[0]!,
            pair[1]!,
            PolyhedralBoundedSolidModeler.UNION,
            false,
            true,
            false,
        );

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(result)).toBe(true);
        expect(
            result.getVerticesList().size() - result.getEdgesList().size() + result.getPolygonsList().size(),
            "Euler characteristic of the glued box",
        ).toBe(2);
        expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(result) - 2.0)).toBeLessThanOrEqual(1e-12);

        // Action
        const minmax = result.getMinMax();

        // Assert
        expect(minmax[0]).toBe(-0.5);
        expect(minmax[3]).toBe(1.5);
    });

    it("given_halfOffsetTouchingBoxes_when_runningUnion_then_brepIsValid", () => {
        // 1. Arrange
        // Two unit cubes sharing only part of their x=0.5 face (B is shifted
        // half a unit in z), so several vertices of B fall on the interior of
        // A's face — classic figure-15.10 vertex-on-edge case.
        const solidA = createBox(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const solidB = createBox(1.0, 1.0, 1.0, 1.0, 0.0, 0.5);

        // Action
        const result = PolyhedralBoundedSolidModeler.setOp(solidA, solidB, PolyhedralBoundedSolidModeler.UNION, false);

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(result, false)).toBe(true);
        // L-shaped extrusion: 12 vertices, 18 edges, 8 faces (V-E+F = 2).
        expect(
            result.getVerticesList().size() - result.getEdgesList().size() + result.getPolygonsList().size(),
            "Euler characteristic for L-shaped union",
        ).toBe(2);
    });

    it("given_partiallyOverlappingFaces_when_runningIntersection_then_contactSliceProduced", () => {
        // 1. Arrange
        // Stacked half-overlap pair: shared face is a sub-rectangle of A's
        // top face and B's bottom face → figure 15.11 partial coplanar overlap.
        const pair = CsgSampleCorpusFixtures.createPair(CsgSampleCorpus.STACKED_BLOCKS);

        // Action
        const result = PolyhedralBoundedSolidModeler.setOp(
            pair[0]!,
            pair[1]!,
            PolyhedralBoundedSolidModeler.INTERSECTION,
            false,
        );

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(result, false)).toBe(true);
        // Contact lamina: 2 coincident polygons (top and bottom of zero-thickness slab)
        expect(result.getPolygonsList().size()).toBe(2);
        expect(result.getVerticesList().size()).toBe(4);
    });

    it("given_lShapedExternalContact_when_runningUnion_then_brepIsValid", () => {
        // 1. Arrange
        // L-shaped pair from MANT1988 §15.1 — its UNION exercises the
        // coplanar V/F path at the inner-corner vertex (figure 15.12 analog).
        const pair = SimpleTestGeometryLibrary.createTestObjectPairMANT1988_15_1();

        // Action
        const result = PolyhedralBoundedSolidModeler.setOp(
            pair[0]!,
            pair[1]!,
            PolyhedralBoundedSolidModeler.UNION,
            false,
        );

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(result, false)).toBe(true);
        expect(
            result.getVerticesList().size() - result.getEdgesList().size() + result.getPolygonsList().size(),
            "Euler characteristic for MANT1988 §15.1 union",
        ).toBe(2);
    });

    it("given_classicReferencePair_when_runningIntersection_then_brepRemainsValid", () => {
        // 1. Arrange
        // Several vertices coincide on the faces that the two solids share
        const pair = SimpleTestGeometryLibrary.createTestObjectPairMANT1988_15_1();

        // Action
        const result = PolyhedralBoundedSolidModeler.setOp(
            pair[0]!,
            pair[1]!,
            PolyhedralBoundedSolidModeler.INTERSECTION,
            false,
        );

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(result, false)).toBe(true);
        expect(result.getPolygonsList().size()).toBeGreaterThan(0);
    });

    it("given_classicReferencePair_when_runningSubtract_then_brepRemainsValid", () => {
        // 1. Arrange
        const pair = SimpleTestGeometryLibrary.createTestObjectPairMANT1988_15_1();

        // Action
        const result = PolyhedralBoundedSolidModeler.setOp(
            pair[0]!,
            pair[1]!,
            PolyhedralBoundedSolidModeler.SUBTRACT,
            false,
        );

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(result, false)).toBe(true);
        expect(result.getPolygonsList().size()).toBeGreaterThan(0);
    });
});
