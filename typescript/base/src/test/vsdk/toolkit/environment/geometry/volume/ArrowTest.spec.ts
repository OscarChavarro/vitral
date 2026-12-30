import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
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

    it.each([
        [5, 0, 1, -1, 0, 0, 4.5, 0.5, 0, 1, 1, 0, 0],
        [5, 0, 1, -1, 0, 0, 5.5, -0.5, 0, 1, -1, 0, 0],
        [5, 0, 3, -1, 0, 0, 4.5, 0.5, 0, 3, 2, 0, 1],
        [5, 0, 3, -1, 0, 0, 5.5, -0.5, 0, 3, -2, 0, 1],
        [0.25, 0, 9, 0, 0, -1, 5.5, 0.25, 0, 3.5, 2, 0, 1],
        [0.25, 0, 9, 0, 0, -1, 9, 0.25, 0, 0, 0, 0, -1],
        [0.75, 0, 9, 0, 0, -1, 7, 0.75, 0, 2, 0, 0, -1],
    ])(
        "given any crossing of a ray (%d,%d,%d to %d,%d,%d at %d) when the extra information is asked then it is that of its distance",
        (ox, oy, oz, dx, dy, dz, t, px, py, pz, nx, ny, nz) => {
            // 1. Arrange
            const arrow = new Arrow(2, 2, 0.5, 1);
            const ray = new Ray(new Vector3Dd(ox!, oy!, oz!), new Vector3Dd(dx!, dy!, dz!));
            const detail = new RayHit();

            // Action
            arrow.doExtraInformation(ray, t!, detail);

            // Assert
            expect(
                detail
                    .getPoint()
                    .subtract(new Vector3Dd(px!, py!, pz!))
                    .length(),
            ).toBeLessThan(1e-9);
            expect(
                detail
                    .getNormal()
                    .subtract(new Vector3Dd(nx!, ny!, nz!).normalized())
                    .length(),
            ).toBeLessThan(1e-9);
            expect(detail.getRay()!.getT()).toBeCloseTo(t!, 9);
        },
    );

    it("given a ray from inside when it reaches both parts at once then there is a hit", () => {
        // 1. Arrange
        const arrow = new Arrow(2, 2, 0.5, 1);
        const ray = new Ray(new Vector3Dd(0.25, 0, 1), new Vector3Dd(0, 0, 1));
        const hit = new RayHit();

        // Action
        const hitRay = arrow.doIntersectionFirstHit(ray);
        const found = arrow.doIntersectionFirstHit(ray, hit);

        // Assert
        expect(found).toBe(true);
        expect(hitRay!.getT()).toBeCloseTo(1, 9);
        expect(hit.getRay()!.getT()).toBeCloseTo(1, 9);
    });
});
