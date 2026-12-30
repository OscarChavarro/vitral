// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchyTest.cpp
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { GridTriangleHierarchy } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchy.js";
import { TriangleMeshAccelerationMethod } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.js";
import {
    TriangleAccelerationTestRandom,
    buildSoup,
    buildGrid,
    randomRay,
    expectSameAsBruteForceWith,
} from "./TriangleAccelerationTestSupport.js";

describe("GridTriangleHierarchyTest", () => {
    it("SoupHitsMatchBruteForceExactly", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        buildSoup(3000, positions, indexes);
        const grid = new GridTriangleHierarchy();

        // Action / Assert
        expectSameAsBruteForceWith(grid, positions, indexes, 4000);
        // floor(3000^(1/3) + 1) cells along each axis
        expect(grid.getResolution()).toBe(15);
    }, 120_000);

    it("SharedEdgeGridHitsMatchBruteForceExactly", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        buildGrid(40, positions, indexes);
        const grid = new GridTriangleHierarchy();

        // Action / Assert
        expectSameAsBruteForceWith(grid, positions, indexes, 4000);
    }, 120_000);

    it("CopyAnswersAsTheOriginal", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        buildSoup(500, positions, indexes);
        const grid = new GridTriangleHierarchy();
        const random = new TriangleAccelerationTestRandom(5);

        // Action
        grid.build(positions, indexes);
        const copied = grid.copy();

        // Assert
        expect(copied !== null).toBe(true);
        expect(copied.getMethod() === TriangleMeshAccelerationMethod.VOXEL_GRID).toBe(true);

        // Action
        const matches = copied.matches(Math.trunc(positions.length / 3), Math.trunc(indexes.length / 3));

        // Assert
        expect(matches).toBe(true);

        for (let k = 0; k < 500; k++) {
            // 1. Arrange
            const ray = randomRay(random, k);
            const t0 = [0],
                u0 = [0],
                v0 = [0],
                t1 = [0],
                u1 = [0],
                v1 = [0];
            const tri0 = [-1],
                tri1 = [-1];

            // Action
            const hit0 = grid.firstHit(ray, positions, indexes, t0, u0, v0, tri0);
            const hit1 = copied.firstHit(ray, positions, indexes, t1, u1, v1, tri1);

            // Assert
            expect(hit1, "ray " + k).toBe(hit0);
            if (hit0) {
                expect(tri1[0], "ray " + k).toBe(tri0[0]);
                expect(t1[0], "ray " + k).toBe(t0[0]);
            }
        }
    });

    it("EmptyMeshMisses", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        const grid = new GridTriangleHierarchy();
        const t = [0],
            u = [0],
            v = [0];
        const triangle = [-1];

        // Action
        grid.build(positions, indexes);
        const isHit = grid.firstHit(
            new Ray(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, -1)),
            positions,
            indexes,
            t,
            u,
            v,
            triangle,
        );

        // Assert
        expect(isHit).toBe(false);
        expect(grid.getNodeCount()).toBe(0);
    });
});
