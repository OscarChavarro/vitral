// Port of java/base/src/test/vsdk/toolkit/render/GeometryTessellatorTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { Arrow } from "vsdk/toolkit/environment/geometry/volume/Arrow.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";
import { Prism } from "vsdk/toolkit/environment/geometry/volume/Prism.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Torus } from "vsdk/toolkit/environment/geometry/volume/Torus.js";
import { Tube } from "vsdk/toolkit/environment/geometry/volume/Tube.js";
import { GeometryTessellator } from "vsdk/toolkit/render/GeometryTessellator.js";

const EPS = 1.0e-6;

function expectNear(actual: number, expected: number, eps: number = EPS): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(eps);
}

/**
Exercises the tessellation of the geometries drawn as triangle meshes.
*/
describe("GeometryTessellatorTest", () => {
    it("given_equalCones_when_keysComputed_then_areEqualAndDifferFromOtherCones", () => {
        // 1. Arrange
        const a = new Cone(1, 0.5, 2);
        const b = new Cone(1, 0.5, 2);
        const c = new Cone(1, 0.25, 2);

        // Action
        const ka = GeometryTessellator.meshKey(a);

        // Assert
        expect(ka).toBe("cone/1.0/0.5/2.0");
        expect(GeometryTessellator.meshKey(b)).toBe(ka);
        expect(GeometryTessellator.meshKey(c)).not.toBe(ka);
    });

    it("given_unsupportedGeometry_when_tessellated_then_isNull", () => {
        // 1. Arrange
        const sphere = new Sphere(1);

        // Action
        const arrays = GeometryTessellator.tessellate(sphere, true);

        // Assert
        expect(arrays).toBeNull();
        expect(GeometryTessellator.meshKey(sphere)).toBeNull();
    });

    it("given_cone_when_tessellated_then_sideAndBothCaps", () => {
        // 1. Arrange
        const cone = new Cone(1, 0.5, 2);

        // Action
        const arrays = GeometryTessellator.tessellate(cone, false)!;

        // Assert
        const slices = GeometryTessellator.SLICES;
        expect(arrays.getVertexCount()).toBe((2 * slices + 2 * slices) * 3);
        expect(arrays.getTangents()).toBeNull();
    });

    it("given_arrow_when_tessellatedWithSlices_then_shaftCapHeadAndRing", () => {
        // 1. Arrange
        const arrow = new Arrow(1.0, 0.5, 0.1, 0.2);

        // Action
        const arrays = GeometryTessellator.tessellateArrow(arrow, 16, true);

        // Assert
        // Shaft side (2 per slice), bottom cap (1), head cone (1), ring (2)
        expect(arrays.getVertexCount()).toBe(16 * 6 * 3);
        expect(arrays.getTangents()).not.toBeNull();
        let maxZ = 0;
        for (let i = 2; i < arrays.getPositions().length; i += 3) {
            maxZ = Math.fround(Math.max(maxZ, arrays.getPositions()[i]!));
        }
        expectNear(maxZ, 1.5);
        expect(GeometryTessellator.meshKey(arrow)).toBe("arrow/1.0/0.5/0.1/0.2");
    });

    it("given_box_when_tessellated_then_sixFacesLookOutside", () => {
        // 1. Arrange
        const box = new Box(2, 4, 6);

        // Action
        const arrays = GeometryTessellator.tessellate(box, false)!;

        // Assert
        expect(arrays.getVertexCount()).toBe(6 * 2 * 3);
        const p = arrays.getPositions();
        const n = arrays.getNormals();
        for (let t = 0; t < arrays.getVertexCount(); t += 3) {
            const a = new Vector3Dd(p[3 * t]!, p[3 * t + 1]!, p[3 * t + 2]!);
            const b = new Vector3Dd(p[3 * t + 3]!, p[3 * t + 4]!, p[3 * t + 5]!);
            const c = new Vector3Dd(p[3 * t + 6]!, p[3 * t + 7]!, p[3 * t + 8]!);
            const normal = new Vector3Dd(n[3 * t]!, n[3 * t + 1]!, n[3 * t + 2]!);
            expect(b.subtract(a).crossProduct(c.subtract(a)).dotProduct(normal)).toBeGreaterThan(0);
        }
        expectNear(arrays.getCharacteristicSize(), 6);
    });

    it("given_torus_when_tessellated_then_pointsAreOnItsSurface", () => {
        // 1. Arrange
        const torus = new Torus(2, 0.5);

        // Action
        const arrays = GeometryTessellator.tessellate(torus, false)!;

        // Assert
        expect(arrays.getVertexCount()).toBe(
            GeometryTessellator.TORUS_MAJOR_SEGMENTS * GeometryTessellator.TORUS_MINOR_SEGMENTS * 6,
        );
        const p = arrays.getPositions();
        for (let i = 0; i < p.length; i += 3) {
            const x = p[i]!;
            const y = p[i + 1]!;
            const z = p[i + 2]!;
            // Java: the float products are widened to double by Math.sqrt
            const ring = Math.sqrt(Math.fround(Math.fround(x * x) + Math.fround(y * y))) - 2;
            expectNear(Math.sqrt(ring * ring + Math.fround(z * z)), 0.5);
        }
    });

    it("given_washer_when_tessellated_then_isADoubleSidedRing", () => {
        // 1. Arrange
        const washer = new Tube(0.5, 1, 0);
        const tube = new Tube(0.5, 1, 2);

        // Action
        const ring = GeometryTessellator.tessellate(washer, false)!;
        const walls = GeometryTessellator.tessellate(tube, false)!;

        // Assert
        const slices = GeometryTessellator.SLICES;
        expect(washer.isWasher()).toBe(true);
        expect(ring.getFrontVertexCount()).toBe(slices * 2 * 3);
        expect(ring.getVertexCount()).toBe(2 * slices * 2 * 3);
        // External and internal walls, and two rings
        expect(walls.getVertexCount()).toBe(4 * slices * 2 * 3);
    });

    it("given_squarePrism_when_tessellated_then_wallsAndCaps", () => {
        // 1. Arrange
        const prism = new Prism(4, 1, 2);

        // Action
        const arrays = GeometryTessellator.tessellate(prism, false)!;

        // Assert
        // 4 walls of 2 triangles, and 2 caps of 2 triangles
        expect(arrays.getVertexCount()).toBe((4 * 2 + 2 * 2) * 3);
        expect(GeometryTessellator.meshKey(prism)!.startsWith("prism/2.0/4/")).toBe(true);
    });

    it("given_plane_when_shownMinMaxComputed_then_isASquareAroundTheClosestPoint", () => {
        // 1. Arrange
        const plane = new InfinitePlane(0, 0, 2, -6);

        // Action
        const minmax = GeometryTessellator.calculateInfinitePlaneShownMinMax(plane);
        const arrays = GeometryTessellator.tessellate(plane, false)!;

        // Assert
        const h = GeometryTessellator.INFINITE_PLANE_SIZE / 2;
        expectNear(minmax[0]!, -h);
        expectNear(minmax[4]!, h);
        expectNear(minmax[2]!, 3);
        expectNear(minmax[5]!, 3);
        const tiles = GeometryTessellator.INFINITE_PLANE_TILES;
        expect(arrays.getFrontVertexCount()).toBe(tiles * tiles * 6);
        expect(arrays.getVertexCount()).toBe(2 * tiles * tiles * 6);
    });
});
