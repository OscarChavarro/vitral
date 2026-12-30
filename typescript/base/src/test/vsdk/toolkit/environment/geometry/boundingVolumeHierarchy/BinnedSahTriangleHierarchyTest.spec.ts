// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchyTest.cpp
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { BinnedSahHierarchy } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.js";
import { BinnedSahTriangleHierarchy } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.js";
import {
    addVertex,
    addTriangle,
    buildSoup,
    buildGrid,
    expectSameAsBruteForceWith,
} from "./TriangleAccelerationTestSupport.js";

const expectSameAsBruteForce = (positions: number[], indexes: number[], rayCount: number): void => {
    const hierarchy = new BinnedSahTriangleHierarchy();
    expectSameAsBruteForceWith(hierarchy, positions, indexes, rayCount);
};

describe("BinnedSahTriangleHierarchyTest", () => {
    it("SoupHitsMatchBruteForceExactly", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        buildSoup(3000, positions, indexes);

        // Action / Assert
        expectSameAsBruteForce(positions, indexes, 4000);
    }, 120_000);

    it("SharedEdgeGridHitsMatchBruteForceExactly", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        buildGrid(40, positions, indexes);

        // Action / Assert
        expectSameAsBruteForce(positions, indexes, 4000);
    }, 120_000);

    it("BuildIsDeterministicAndBounded", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        buildSoup(2000, positions, indexes);
        const a = new BinnedSahTriangleHierarchy();
        const b = new BinnedSahTriangleHierarchy();

        // Action
        a.build(positions, indexes);
        b.build(positions, indexes);
        const orderA = a.getHierarchy().getPrimitiveOrder();
        const orderB = b.getHierarchy().getPrimitiveOrder();
        // Every triangle appears exactly once in the leaves.
        const seen: number[] = [];
        for (let i = 0; i < 2000; i++) seen.push(0);

        // Assert
        const hierarchyA = a.getHierarchy();
        for (let i = 0; i < hierarchyA.getNodeCount(); i++) {
            for (let k = 0; k < hierarchyA.getCount(i); k++) {
                seen[orderA[hierarchyA.getLeftOrFirst(i) + k]!]!++;
            }
        }
        expect(b.getNodeCount()).toBe(a.getNodeCount());
        for (let i = 0; i < orderA.length; i++) {
            expect(orderB[i]).toBe(orderA[i]);
        }
        expect(a.getDepth()).toBeLessThanOrEqual(BinnedSahHierarchy.MAXIMUM_DEPTH);
        expect(a.getNodeCount()).toBeLessThanOrEqual(2 * 2000 - 1);
        expect(a.getDepth()).toBeGreaterThan(5);
        for (let i = 0; i < 2000; i++) expect(seen[i], String(i)).toBe(1);
    });

    it("CoincidentCentroidsStillSplit", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        for (let i = 0; i < 100; i++) {
            addVertex(positions, -1, -1, 0);
            addVertex(positions, 1, -1, 0);
            addVertex(positions, 0, 2, 0);
            addTriangle(indexes, 3 * i, 3 * i + 1, 3 * i + 2);
        }
        const hierarchy = new BinnedSahTriangleHierarchy();
        const t = [0],
            u = [0],
            v = [0];
        const triangle = [-1];

        // Action
        hierarchy.build(positions, indexes);

        // Assert
        expect(hierarchy.getNodeCount()).toBeGreaterThan(1);

        // Action
        const isHit = hierarchy.firstHit(
            new Ray(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, -1)),
            positions,
            indexes,
            t,
            u,
            v,
            triangle,
        );

        // Assert
        expect(isHit).toBe(true);
        expect(triangle[0]).toBe(0); // ties go to the lowest index, as brute force
        expect(t[0]).toBeCloseTo(1.0, 12);
    });

    it("EmptyMeshMisses", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        const hierarchy = new BinnedSahTriangleHierarchy();
        const t = [0],
            u = [0],
            v = [0];
        const triangle = [-1];

        // Action
        hierarchy.build(positions, indexes);
        const isHit = hierarchy.firstHit(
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
    });
});
