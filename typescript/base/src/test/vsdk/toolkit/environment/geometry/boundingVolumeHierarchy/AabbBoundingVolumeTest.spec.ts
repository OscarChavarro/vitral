// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBoundingVolumeTest.cpp
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { AabbBoundingVolume } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBoundingVolume.js";
import type { PreRayHitElement } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/PreRayHitElement.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";

const expectVectorEq = (expected: Vector3Dd, actual: Vector3Dd): void => {
    expect([actual.x(), actual.y(), actual.z()]).toEqual([expected.x(), expected.y(), expected.z()]);
};

describe("AabbBoundingVolumeTest", () => {
    it("FiltersAreConservativeAndCopiesAreIndependent", () => {
        // 1. Arrange
        const volume = new AabbBoundingVolume(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        const filter: PreRayHitElement = volume;
        const hit = new Ray(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0));
        const miss = new Ray(new Vector3Dd(-5, 3, 0), new Vector3Dd(1, 0, 0));

        // Action
        const hitMayIntersect = filter.mayIntersect(hit);
        const missMayIntersect = filter.mayIntersect(miss);
        const firstMayIntersectBefore = filter.mayIntersectBefore(hit, 4.0);
        const secondMayIntersectBefore = filter.mayIntersectBefore(hit, 3.0);
        const containsPoint = volume.containsPoint(new Vector3Dd(0, 0, 0), 0.0);
        const copy = volume.copy();

        // Assert
        expect(hitMayIntersect).toBe(true);
        expect(missMayIntersect).toBe(false);
        expect(firstMayIntersectBefore).toBe(true);
        expect(secondMayIntersectBefore).toBe(false);
        expect(containsPoint).toBe(true);
        expectVectorEq(new Vector3Dd(1, 1, 1), copy.axisAlignedExtent().getMax());
        expect(copy.isUnbounded()).toBe(false);
        expect(new AabbBoundingVolume().isUnbounded()).toBe(true);
    });
});
