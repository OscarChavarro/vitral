import { describe, expect, it } from "vitest";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { CellSolid } from "./CellSolid.js";
import { OrientedBox, PolyhedralBoundedSolidVolumeOracle } from "./PolyhedralBoundedSolidVolumeOracle.js";

const translation = PolyhedralBoundedSolidVolumeOracle.translation;

/**
Lamina policy (decision of 2026-11-16): a lamina, two faces back to back
with zero volume, is a valid result. The intersection of two solids that
share part of a face is returned as such a lamina, not as the regularised
empty set, because it is topologically sound and easy to display. A
collapsed lamina, whose area is below EPSILON scaled by the square of the
model scale, is not valid. Tolerances follow the size of the model, so a
small lamina is valid at its own scale; collapsed means a sliver.
 */
describe("LaminaPolicyTest", () => {
    /**
    A right triangle lamina with legs `length` and `height` (area
    length height / 2) in the plane z = 0. With length 1 the model scale is
    about 1.
    */
    function triangleLamina(length: number, height: number): PolyhedralBoundedSolid {
        const solid = new PolyhedralBoundedSolid();

        PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(0, 0, 0), 1, 1);
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2, new Vector3Dd(length, 0, 0));
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 2, 3, new Vector3Dd(0, height, 0));
        PolyhedralBoundedSolidEulerOperators.smef(solid, 1, 3, 1, 2);
        return solid;
    }

    it("given_blocksSharingPartOfAFace_when_intersecting_then_validLamina", () => {
        // 1. Arrange
        const a = new OrientedBox(2, 2, 1, translation(0, 0, 0)).toSolid();
        const b = new OrientedBox(1, 1, 1, translation(0.5, 0.5, 1.0)).toSolid();

        const result = PolyhedralBoundedSolidModeler.setOp(a, b, PolyhedralBoundedSolidModeler.INTERSECTION);

        // Action
        const summary = PolyhedralBoundedSolidTopologySummary.from(result);

        // Assert
        expect(PolyhedralBoundedSolidModeler.isEmptyResult(result)).toBe(false);
        expect(result.getPolygonsList().size()).toBe(2);
        expect(summary.getShellCount()).toBe(1);
        expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(result) - 0.0)).toBeLessThanOrEqual(1.0e-12);

        // Action
        const isStrictValid = PolyhedralBoundedSolidValidationEngine.validateStrict(result, new StringBuilder());

        // Assert
        expect(isStrictValid).toBe(true);
    });

    /**
    A shared part that is not the intersection of two convex faces gives no
    lamina: the regularised answer, the empty solid, is returned.
    */
    it("given_solidsSharingANonConvexPart_when_intersecting_then_emptyAndTheOthersKeepTheVolume", () => {
        // 1. Arrange
        const below = CellSolid.ofBoxes(0, 0, 0, 4, 4, 1);
        const above = CellSolid.ofBoxes(1, 1, 1, 3, 2, 2, 1, 2, 1, 2, 3, 2);
        const identity = new Matrix4x4d();

        // Action
        const common = PolyhedralBoundedSolidModeler.setOp(
            below.toSolid(identity),
            above.toSolid(identity),
            PolyhedralBoundedSolidModeler.INTERSECTION,
        );
        const union = PolyhedralBoundedSolidModeler.setOp(
            below.toSolid(identity),
            above.toSolid(identity),
            PolyhedralBoundedSolidModeler.UNION,
        );

        // Assert
        expect(PolyhedralBoundedSolidModeler.isEmptyResult(common)).toBe(true);
        expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(union) - 19.0)).toBeLessThanOrEqual(1.0e-12);
    });

    it("given_laminaWithRealArea_when_validatedStrictly_then_valid", () => {
        // 1. Arrange
        const lamina = triangleLamina(1.0, 1.0e-2);

        // Action
        const isStrictValid = PolyhedralBoundedSolidValidationEngine.validateStrict(lamina, new StringBuilder());

        // Assert
        expect(isStrictValid).toBe(true);
    });

    it("given_collapsedLamina_when_validatedStrictly_then_rejected", () => {
        // 1. Arrange
        const lamina = triangleLamina(1.0, 1.0e-7);
        const report = new StringBuilder();

        // Action
        const isStrictValid = PolyhedralBoundedSolidValidationEngine.validateStrict(lamina, report);

        // Assert
        // A sliver this thin has no measurable plane either; either report
        // rejects it.
        const text = report.toString();
        expect(isStrictValid).toBe(false);
        expect(text.includes("is collapsed") || text.includes("was not able to compute containing plane"), text).toBe(
            true,
        );
    });
});
