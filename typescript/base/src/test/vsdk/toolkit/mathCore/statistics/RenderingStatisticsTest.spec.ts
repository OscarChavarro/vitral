import { describe, expect, it } from "vitest";
import { PolyhedralBoundedSolidStatistics } from "vsdk/toolkit/mathCore/statistics/PolyhedralBoundedSolidStatistics.js";
import { RaytraceStatistics } from "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.js";
import { RenderingStatistics } from "vsdk/toolkit/mathCore/statistics/RenderingStatistics.js";

describe("RenderingStatisticsTest", () => {
    it("validates primitive counter keys", () => {
        // Action
        RenderingStatistics.resetPrimitiveCounters();
        RenderingStatistics.accumulatePrimitiveCount(0, 2);

        // Assert
        expect(RaytraceStatistics.isEnabled()).toBe(false);
        expect(PolyhedralBoundedSolidStatistics.isEnabled()).toBe(false);

        // Action / Assert
        expect(() => RenderingStatistics.accumulatePrimitiveCount(-1, 1)).toThrow(RangeError);
    });
});
