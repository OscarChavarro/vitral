import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";

function expectNear(actual: Vector3Dd, expected: Vector3Dd): void {
    expect(actual.subtract(expected).length()).toBeLessThan(1e-9);
}

// Operations based on the equation ax + by + cz + d = 0, also when the normal
// (a, b, c) is not unitary.
describe("InfinitePlaneEquationTest", () => {
    it.each([1, 4, 0.1])("given a plane scaled by %d when a point is projected or mirrored then it is right", (s) => {
        // 1. Arrange
        // The plane 2x + y + 2z = 9, at distance 3 from the origin
        const plane = new InfinitePlane(2 * s, s, 2 * s, -9 * s);
        const p = new Vector3Dd(5, 1, 6);

        // Action
        const projected = plane.projectPoint(p);
        const mirrored = plane.mirrorPoint(p);
        const origin = plane.projectPoint(new Vector3Dd());

        // Assert
        expect(plane.pointDistance(projected)).toBeCloseTo(0, 9);
        expectNear(mirrored, projected.add(projected).subtract(p));
        expectNear(p.subtract(projected).crossProduct(new Vector3Dd(2, 1, 2)), new Vector3Dd());
        expectNear(origin, new Vector3Dd(2, 1, 2));
    });

    it("given a normal of any length when set from a point then the plane contains the point", () => {
        // 1. Arrange
        const plane = new InfinitePlane(1, 0, 0, 0);
        const p = new Vector3Dd(3, 4, 5);

        // Action
        plane.setFromPointNormal(p, new Vector3Dd(0, 0, 10));

        // Assert
        expect(plane.pointDistance(p)).toBeCloseTo(0, 9);
        expectNear(plane.getNormal(), new Vector3Dd(0, 0, 1));
        expect(plane.getD()).toBeCloseTo(-5, 9);
    });
});
