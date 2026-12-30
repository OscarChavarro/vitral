import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { BrepMeasures } from "./BrepMeasures.js";

const EPSILON = 1e-9;

// Bottom and top radii
const RADII: [number, number][] = [
    [2, 1],
    [1, 2],
    [2, 0],
    [0, 2],
    [1.5, 1.5],
];

function expectNear(actual: Vector3Dd, expected: Vector3Dd): void {
    expect(actual.subtract(expected).length()).toBeLessThan(EPSILON);
}

function firstHit(cone: Cone, origin: Vector3Dd, direction: Vector3Dd): RayHit | null {
    const hit = new RayHit();
    return cone.doIntersectionFirstHit(new Ray(origin, direction), hit) ? hit : null;
}

// Pseudorandom number from 0 to 1, always the same sequence.
function createRandom(): () => number {
    let seed = 77;
    return () => {
        seed = (seed * 16807) % 65521;
        return seed / 65521;
    };
}

// Intersection of rays with cylinders, cones and truncated cones, and their
// boundary representations.
describe("ConeTest", () => {
    it.each(RADII)(
        "given radii %d and %d when hit from the side then the normal is that of the side",
        (bottom, top) => {
            // 1. Arrange
            // At half height the radius is the mean of both
            const cone = new Cone(bottom, top, 2);

            // Action
            const hit = firstHit(cone, new Vector3Dd(5, 0, 1), new Vector3Dd(-1, 0, 0))!;
            const fromInside = firstHit(cone, new Vector3Dd(0, 0, 1), new Vector3Dd(0, 1, 0))!;

            // Assert
            expectNear(hit.getPoint(), new Vector3Dd((bottom + top) / 2, 0, 1));
            expectNear(hit.getNormal(), new Vector3Dd(2, 0, bottom - top).normalized());
            expectNear(fromInside.getPoint(), new Vector3Dd(0, (bottom + top) / 2, 1));
        },
    );

    it("given a cylinder when its caps are hit then their normals point outwards", () => {
        // 1. Arrange
        const cylinder = new Cone(1.5, 1.5, 2);

        // Action
        const fromBelow = firstHit(cylinder, new Vector3Dd(0.5, 0, -3), new Vector3Dd(0, 0, 1))!;
        const fromAbove = firstHit(cylinder, new Vector3Dd(0.5, 0, 6), new Vector3Dd(0, 0, -1))!;

        // Assert
        expectNear(fromBelow.getPoint(), new Vector3Dd(0.5, 0, 0));
        expectNear(fromBelow.getNormal(), new Vector3Dd(0, 0, -1));
        expectNear(fromAbove.getPoint(), new Vector3Dd(0.5, 0, 2));
        expectNear(fromAbove.getNormal(), new Vector3Dd(0, 0, 1));
    });

    it("given a ray parallel to a line of the side when intersected then hits the opposite side", () => {
        // 1. Arrange
        // The direction of the line from (1, 0, 0) to the apex (0, 0, 1)
        const cone = new Cone(1, 0, 1);

        // Action
        const hit = firstHit(cone, new Vector3Dd(0, 0, 0.5), new Vector3Dd(-1, 0, 1).normalized())!;

        // Assert
        expectNear(hit.getPoint(), new Vector3Dd(-0.25, 0, 0.75));
    });

    it("given invalid sizes when intersected then there is no hit", () => {
        // 1. Arrange
        const cones = [new Cone(1, 1, 0), new Cone(-1, 1, 1), new Cone(1, Number.NaN, 1)];

        // Action
        const hits = cones.map((cone) => firstHit(cone, new Vector3Dd(5, 0, 0.1), new Vector3Dd(-1, 0, 0)));

        // Assert
        expect(hits).toEqual([null, null, null]);
    });

    it.each(RADII)(
        "given radii %d and %d when hit by random rays then they agree with the containment",
        (bottom, top) => {
            const random = createRandom();
            const cone = new Cone(bottom, top, 2);
            for (let i = 0; i < 500; i++) {
                // 1. Arrange
                const origin = new Vector3Dd(8 * random() - 4, 8 * random() - 4, 8 * random() - 3);
                const target = new Vector3Dd(4 * random() - 2, 4 * random() - 2, 2 * random());
                const ray = new Ray(origin, target.subtract(origin));
                const inside = cone.doContainmentTest(origin, EPSILON) === Geometry.INSIDE;
                const distanceHit = new RayHit(RayHit.DETAIL_NONE, false);

                // Action
                const hit = firstHit(cone, ray.getOrigin(), ray.getDirection());
                const hasDistance = cone.doIntersectionFirstHit(ray, distanceHit);

                // Assert
                expect(hasDistance).toBe(hit !== null);
                if (inside || cone.doContainmentTest(target, EPSILON) === Geometry.INSIDE) {
                    expect(hit).not.toBeNull();
                }
                if (hit === null) {
                    continue;
                }
                expect(distanceHit.getHitDistance()).toBe(hit.getRay()!.getT());
                expect(cone.doContainmentTest(hit.getPoint(), 1e-6)).toBe(Geometry.LIMIT);
                expect(hit.getNormal().dotProduct(ray.getDirection()) > 0).toBe(inside);
            }
        },
    );

    it.each(RADII)("given radii %d and %d when exported then the solid has the volume of the cone", (bottom, top) => {
        // 1. Arrange
        const cone = new Cone(bottom, top, 3);
        const volume = Math.PI * (bottom * bottom + bottom * top + top * top);

        for (const heightDivisions of [1, 3]) {
            // Action
            const solid = cone.exportToPolyhedralBoundedSolid(60, heightDivisions);

            // Assert
            expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
            expect(Math.abs(BrepMeasures.volume(solid) - volume)).toBeLessThan(0.01 * volume);
            expect(BrepMeasures.maximumZ(solid)).toBeCloseTo(3, 9);
        }
    });

    it("given a cone with its apex below when exported without caps then the lamina has no volume", () => {
        // 1. Arrange
        const cone = new Cone(0, 2, 3);

        // Action
        const solid = cone.exportToPolyhedralBoundedSolid(12, 1, false);

        // Assert
        expect(solid.getPolygonsList().size()).toBe(24);
        expect(BrepMeasures.volume(solid)).toBeCloseTo(0, 9);
        expect(BrepMeasures.maximumZ(solid)).toBeCloseTo(3, 9);
    });

    it.each([
        [5, 0, 1, -1, 0, 0, 3.5, 1.5, 0, 1, 2, 0, 1],
        [5, 0, 1, -1, 0, 0, 6.5, -1.5, 0, 1, -2, 0, 1],
        [0.5, 0, 5, 0, 0, -1, 3, 0.5, 0, 2, 0, 0, 1],
        [0.5, 0, 5, 0, 0, -1, 5, 0.5, 0, 0, 0, 0, -1],
    ])(
        "given any crossing of a ray (%d,%d,%d to %d,%d,%d at %d) when the extra information is asked then it is that of its distance",
        (ox, oy, oz, dx, dy, dz, t, px, py, pz, nx, ny, nz) => {
            // 1. Arrange
            const cone = new Cone(2, 1, 2);
            const ray = new Ray(new Vector3Dd(ox!, oy!, oz!), new Vector3Dd(dx!, dy!, dz!));
            const detail = new RayHit();

            // Action
            cone.doExtraInformation(ray, t!, detail);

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
});
