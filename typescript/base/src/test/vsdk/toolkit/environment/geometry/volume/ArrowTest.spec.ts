import { describe, expect, it } from "vitest";
import { Arrow } from "vsdk/toolkit/environment/geometry/volume/Arrow.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { BrepMeasures } from "./BrepMeasures.js";

// Boundary representation of an arrow along +Z: a cylinder from z = 0 and a
// cone on top of it.
describe("ArrowTest", () => {
    it.each([
        [0.5, 1, 1],
        [0.5, 1, 3],
        [1, 0.5, 1],
        [1, 0.5, 4],
        [1, 1, 1],
        [1, 1, 3],
    ])("given radii %d and %d and %d divisions when exported then it has the volume of the arrow", (base, head, n) => {
        // 1. Arrange
        const arrow = new Arrow(2, 3, base, head);
        const volume = Math.PI * (2 * base * base + head * head);

        // Action
        const solid = arrow.exportToPolyhedralBoundedSolid(60, n);

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
        expect(Math.abs(BrepMeasures.volume(solid) - volume)).toBeLessThan(0.01 * volume);
        expect(BrepMeasures.maximumZ(solid)).toBeCloseTo(5, 9);
    });
});
