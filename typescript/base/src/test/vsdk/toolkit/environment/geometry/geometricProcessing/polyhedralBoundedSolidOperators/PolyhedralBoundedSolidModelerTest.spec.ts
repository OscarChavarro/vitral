import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { PolyhedralBoundedSolidVolumeOracle } from "./PolyhedralBoundedSolidVolumeOracle.js";

/**
Translation of the sweep cases of Java's `PolyhedralBoundedSolidModelerTest`.

Traceability: [MANT1988] Ch. 12 (sweeps).
*/
describe("PolyhedralBoundedSolidModelerTest", () => {
    it.each([
        [1, 2, 1, 36],
        [0, 2, 1, 25],
        [1, 2, 0, 25],
        [0, 2, 0, 14],
    ])(
        "given_aWire_when_sweptAroundTheAxis_then_isTheSolidOfItsFrustums (radii %d, %d, %d)",
        (start, middle, end, vertices) => {
            // 1. Arrange
            const sides = 12;
            const solid = new PolyhedralBoundedSolid();
            PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(0, start, 0), 1, 1);
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2, new Vector3Dd(1, middle, 0));
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 2, 3, new Vector3Dd(4, end, 0));
            const unitArea = (sides / 2.0) * Math.sin((2 * Math.PI) / sides);
            const expected =
                (unitArea / 3) *
                (start * start + start * middle + middle * middle + 3 * (middle * middle + middle * end + end * end));

            // Action
            PolyhedralBoundedSolidModeler.rotationalSweepExtrudeWireAroundXAxis(solid, sides);

            // Assert
            expect(solid.getVerticesList().size()).toBe(vertices);
            expect(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).toBe(true);
            expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(solid))).toBeCloseTo(expected, 9);
        },
    );
});
