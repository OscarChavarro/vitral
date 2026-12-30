import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Vertex } from "vsdk/toolkit/environment/geometry/element/Vertex.js";
import { TriangleStripMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.js";

/** A strip looking up at z = -1 and another one looking down at z = 1. */
function buildTwoStrips(): TriangleStripMesh {
    const vertexes: Vertex[] = [];
    for (const z of [-1, 1]) {
        for (let i = 0; i < 4; i++) {
            vertexes.push(new Vertex(new Vector3Dd(Math.trunc(i / 2), i % 2, z)));
        }
    }
    const mesh = new TriangleStripMesh();
    mesh.setVertexes(vertexes);
    mesh.setStrips([[0, 2, 1, 3], null, [0, 1], [0, 1, 8], [4, 5, 6, 7]]);
    return mesh;
}

// Port of the intersection cases of Java's TriangleStripMeshTest.
describe("TriangleStripMeshTest", () => {
    it("given_twoStrips_when_aRayIsTraced_then_theNearestOneIsHit", () => {
        // 1. Arrange
        const mesh = buildTwoStrips();
        const down = new Vector3Dd(0, 0, -1);

        // One in each triangle
        for (const x of [0.25, 0.75]) {
            const ray = new Ray(new Vector3Dd(x, x, 5), down);
            const hit = new RayHit();
            const onlyDistance = new RayHit(RayHit.DETAIL_NONE, false);

            // Action
            const found = mesh.doIntersectionFirstHit(ray, hit);
            const foundDistance = mesh.doIntersectionFirstHit(ray, onlyDistance);
            const hitRay = mesh.doIntersectionFirstHit(ray);

            // Assert
            expect(found && foundDistance).toBe(true);
            expect(mesh.doIntersectionFirstHit(ray, null)).toBe(true);
            expect(hit.getRay()!.getT()).toBeCloseTo(4, 12);
            expect(onlyDistance.getHitDistance()).toBeCloseTo(4, 12);
            expect(hitRay!.getT()).toBeCloseTo(4, 12);
            expect(
                hit
                    .getPoint()
                    .subtract(new Vector3Dd(x, x, 1))
                    .length(),
            ).toBeLessThan(1e-12);
            expect(hit.getNormal().z()).toBeCloseTo(-1, 12);
        }

        const misses = [
            new Ray(new Vector3Dd(1.5, 0.25, 5), down),
            new Ray(new Vector3Dd(0.25, -0.25, 5), down),
            new Ray(new Vector3Dd(0.25, 0.25, -5), down),
            new Ray(new Vector3Dd(0.25, 0.25, 5), new Vector3Dd(1, 0, 0)),
        ];
        for (const miss of misses) {
            expect(mesh.doIntersectionFirstHit(miss, new RayHit())).toBe(false);
            expect(mesh.doIntersectionFirstHit(miss)).toBeNull();
        }
        expect(new TriangleStripMesh().doIntersectionFirstHit(misses[0]!, new RayHit())).toBe(false);
    });

    it("given_twoStrips_when_theExtraInformationIsAsked_then_itIsThatOfTheTriangleAtTheDistance", () => {
        // 1. Arrange
        const mesh = buildTwoStrips();

        for (const x of [0.25, 0.75]) {
            const ray = new Ray(new Vector3Dd(x, x, 5), new Vector3Dd(0, 0, -1));
            const near = new RayHit();
            const far = new RayHit();

            // Action
            mesh.doExtraInformation(ray, 4 + 1e-9, near);
            mesh.doExtraInformation(ray, 6 + 1e-9, far);

            // Assert
            expect(near.getPoint().z()).toBeCloseTo(1, 8);
            expect(near.getNormal().z()).toBeCloseTo(-1, 12);
            expect(far.getPoint().z()).toBeCloseTo(-1, 8);
            expect(far.getNormal().z()).toBeCloseTo(1, 12);
        }
    });
});
