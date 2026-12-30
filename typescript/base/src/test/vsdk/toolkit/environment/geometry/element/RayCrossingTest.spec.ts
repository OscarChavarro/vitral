// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/element/RayCrossingTest.cpp
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Torus } from "vsdk/toolkit/environment/geometry/volume/Torus.js";
import { RayCrossingTestCollector } from "./RayCrossingTestCollector.js";

describe("RayCrossingTest", () => {
    it("SpherePreservesAffineParameterAndOrdersRoots", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0));
        const hits = new RayCrossingTestCollector();

        // Action
        const support = sphere.emitRayCrossings(ray, new RayCrossingQuery(0, 10), hits);

        // Assert
        expect(support).toBe(RayCrossingSupport.Supported);
        expect(hits.roots.size()).toBe(2);
        expect(hits.roots.get(0)).toBe(1);
        expect(hits.roots.get(1)).toBe(2);
        expect(hits.geometries.get(0)).toBe(sphere);
        expect(hits.kinds.get(0)).toBe(RayCrossingKind.Entering);
        expect(hits.kinds.get(1)).toBe(RayCrossingKind.Leaving);
    });

    it("InteriorTangentAndClippedIntervals", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const inside = new RayCrossingTestCollector(),
            tangent = new RayCrossingTestCollector(),
            clipped = new RayCrossingTestCollector(),
            zero = new RayCrossingTestCollector();
        const invalid = new Ray().withDirection(new Vector3Dd(0, 0, 0));

        // Action
        sphere.emitRayCrossings(
            new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10),
            inside,
        );
        sphere.emitRayCrossings(
            new Ray(new Vector3Dd(-2, 1, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10),
            tangent,
        );
        sphere.emitRayCrossings(
            new Ray(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(2.5, 3.5),
            clipped,
        );
        sphere.emitRayCrossings(invalid, new RayCrossingQuery(0, 10), zero);

        // Assert
        expect(inside.roots.size()).toBe(1);
        expect(inside.roots.get(0)).toBe(1);
        expect(tangent.roots.size()).toBe(1);
        expect(tangent.roots.get(0)).toBe(2);
        expect(tangent.kinds.get(0)).toBe(RayCrossingKind.Tangent);
        expect(clipped.roots.isEmpty()).toBe(true);
        expect(zero.roots.isEmpty()).toBe(true);
    });

    it("UnsupportedIsDifferentFromMiss", () => {
        // 1. Arrange
        const unsupported = new Torus(2, 1);
        const sphere = new Sphere(1);
        const ray = new Ray(new Vector3Dd(3, 0, 0), new Vector3Dd(1, 0, 0));
        const hits = new RayCrossingTestCollector();

        // Action
        const unsupportedSupport = unsupported.emitRayCrossings(ray, new RayCrossingQuery(0, 10), hits);
        const sphereSupport = sphere.emitRayCrossings(ray, new RayCrossingQuery(0, 10), hits);

        // Assert
        expect(unsupportedSupport).toBe(RayCrossingSupport.Unsupported);
        expect(sphereSupport).toBe(RayCrossingSupport.Supported);
        expect(hits.roots.isEmpty()).toBe(true);
    });
});
