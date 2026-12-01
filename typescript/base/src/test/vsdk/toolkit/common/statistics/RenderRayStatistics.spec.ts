// Port of cpp/base/src/test/render_ray_statistics_tests.cpp
import { test } from "vitest";
import { expectEq } from "../../../../GTestAssertions.js";
import { RenderRayStatistics } from "vsdk/toolkit/common/statistics/RenderRayStatistics.js";

test("RenderRayStatisticsTest_StartsCleared", () => {
    const statistics = new RenderRayStatistics();
    expectEq(0, statistics.getRays());
    expectEq(0, statistics.getShadowRays());
    expectEq(0, statistics.getShadowCacheHits());
    expectEq(0, statistics.getReflectedRays());
    expectEq(0, statistics.getRefractedRays());
    expectEq(0, statistics.getTransmittedRays());
});

test("RenderRayStatisticsTest_RecordsEachPurpose", () => {
    const statistics = new RenderRayStatistics();
    statistics.recordRay();
    statistics.recordRay();
    statistics.recordShadowRay();
    statistics.recordShadowCacheHit();
    statistics.recordReflectedRay();
    statistics.recordRefractedRay();
    statistics.recordRefractedRay();
    statistics.recordTransmittedRay();
    expectEq(2, statistics.getRays());
    expectEq(1, statistics.getShadowRays());
    expectEq(1, statistics.getShadowCacheHits());
    expectEq(1, statistics.getReflectedRays());
    expectEq(2, statistics.getRefractedRays());
    expectEq(1, statistics.getTransmittedRays());

    statistics.clear();
    expectEq(0, statistics.getRays());
    expectEq(0, statistics.getRefractedRays());
});

test("RenderRayStatisticsTest_AddsPerThreadParts", () => {
    const total = new RenderRayStatistics();
    const parts: RenderRayStatistics[] = [
        new RenderRayStatistics(),
        new RenderRayStatistics(),
        new RenderRayStatistics(),
    ];
    for (let i = 0; i < 3; i++) {
        for (let j = 0; j <= i; j++) {
            parts[i]!.recordShadowRay();
            parts[i]!.recordRay();
        }
        parts[i]!.recordShadowCacheHit();
    }
    for (let i = 0; i < 3; i++) {
        total.add(parts[i]!);
    }
    expectEq(6, total.getShadowRays());
    expectEq(6, total.getRays());
    expectEq(3, total.getShadowCacheHits());
    expectEq(3, parts[2]!.getShadowRays());
});
