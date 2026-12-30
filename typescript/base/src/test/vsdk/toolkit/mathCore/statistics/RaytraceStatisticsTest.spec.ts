// Port of cpp/base/src/test/vsdk/toolkit/mathCore/statistics/RaytraceStatisticsTest.cpp
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RaytraceStatistics } from "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.js";
import { BinnedSahTriangleHierarchy } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.js";
import { TriangleAccelerationStructure } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.js";
import { buildGrid } from "../../environment/geometry/boundingVolumeHierarchy/TriangleAccelerationTestSupport.js";

describe("RaytraceStatisticsTest", () => {
    it("CountsHierarchyWork", () => {
        // 1. Arrange
        const positions: number[] = [];
        const indexes: number[] = [];
        buildGrid(20, positions, indexes);
        const hierarchy = new BinnedSahTriangleHierarchy();
        hierarchy.build(positions, indexes);
        const ray = new Ray(new Vector3Dd(0.31, -0.27, 2), new Vector3Dd(0, 0, -1));
        const t = [0],
            u = [0],
            v = [0];
        const triangle = [-1];

        RaytraceStatistics.setEnabled(false);

        // Action
        RaytraceStatistics.reset();
        const isFirstHit = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);

        // Assert
        expect(isFirstHit).toBe(true);
        expect(RaytraceStatistics.getPrimitiveLevelTraversals()).toBe(0);

        // Action
        RaytraceStatistics.setEnabled(true);
        const isSecondHit = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);
        const visits = RaytraceStatistics.getPrimitiveLevelNodeVisits();
        const tests = RaytraceStatistics.getPrimitiveLevelPrimitiveTests();

        // Assert
        expect(isSecondHit).toBe(true);
        expect(RaytraceStatistics.getPrimitiveLevelTraversals()).toBe(1);
        expect(visits).toBeGreaterThan(0);
        expect(tests).toBeGreaterThan(0);
        expect(tests).toBeLessThan(Math.trunc(indexes.length / 3));
        expect(visits).toBeLessThanOrEqual(hierarchy.getNodeCount());

        // Action
        TriangleAccelerationStructure.firstHitBruteForce(ray, positions, indexes, t, u, v, triangle);

        // Assert
        expect(RaytraceStatistics.getPrimitiveLevelTraversals()).toBe(2);
        expect(RaytraceStatistics.getPrimitiveLevelPrimitiveTests()).toBe(tests + Math.trunc(indexes.length / 3));
        expect(RaytraceStatistics.getPrimitiveLevelNodeVisits()).toBe(visits);

        // Clean up
        RaytraceStatistics.setEnabled(false);
        RaytraceStatistics.reset();
    });
});
