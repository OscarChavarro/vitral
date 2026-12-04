// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethodTest.cpp
import { describe, expect, it } from "vitest";
// Loaded for its side effect: it installs the factory that `TriangleAccelerationStructure.create` uses.
import "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchy.js";
import { TriangleAccelerationStructure } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.js";
import { TriangleMeshAccelerationMethod } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.js";
import { TriangleMeshAccelerationMethodUtil } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethodUtil.js";

describe("TriangleMeshAccelerationMethodTest", () => {
    it("NamesRoundTrip", () => {
        for (let code = 0; code < TriangleMeshAccelerationMethodUtil.COUNT; code++) {
            // 1. Arrange
            const method = TriangleMeshAccelerationMethodUtil.fromCode(code);
            const parsed = [TriangleMeshAccelerationMethod.BRUTE_FORCE];

            // Action
            const isParsed = TriangleMeshAccelerationMethodUtil.fromName(
                TriangleMeshAccelerationMethodUtil.name(method),
                parsed,
            );

            // Assert
            expect(isParsed).toBe(true);
            expect(parsed[0] === method).toBe(true);
        }

        // 1. Arrange
        const unused = [TriangleMeshAccelerationMethod.BRUTE_FORCE];
        const voxel = [TriangleMeshAccelerationMethod.BRUTE_FORCE];

        // Action
        const isUnusedParsed = TriangleMeshAccelerationMethodUtil.fromName("octree", unused);
        const created = TriangleAccelerationStructure.create(TriangleMeshAccelerationMethod.BRUTE_FORCE);
        const isVoxelParsed = TriangleMeshAccelerationMethodUtil.fromName("voxel", voxel);
        const grid = TriangleAccelerationStructure.create(voxel[0]!);

        // Assert
        expect(isUnusedParsed).toBe(false);
        expect(created === null).toBe(true);
        expect(isVoxelParsed).toBe(true);
        expect(grid !== null).toBe(true);
        expect(grid!.getMethod() === TriangleMeshAccelerationMethod.VOXEL_GRID).toBe(true);
    });
});
