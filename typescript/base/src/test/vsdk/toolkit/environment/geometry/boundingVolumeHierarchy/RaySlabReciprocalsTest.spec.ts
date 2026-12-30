// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocalsTest.cpp
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { RaySlabReciprocals } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.js";

describe("RaySlabReciprocalsTest", () => {
    it("DegenerateComponentsUseTheOriginTest", () => {
        // Action
        const r = new RaySlabReciprocals(new Vector3Dd(2.0, 5e-13, -4.0));
        const edge = new RaySlabReciprocals(new Vector3Dd(1e-12, -1e-12, 0.0));

        // Assert
        expect(r.getInverseX()).toBe(0.5);
        expect(r.isDegenerateX()).toBe(false);
        expect(r.isDegenerateY()).toBe(true);
        expect(r.getInverseY()).toBe(0.0);
        expect(r.getInverseZ()).toBe(-0.25);
        expect(r.isDegenerateZ()).toBe(false);
        expect(edge.isDegenerateX()).toBe(false);
        expect(edge.isDegenerateY()).toBe(false);
        expect(edge.isDegenerateZ()).toBe(true);
    });
});
