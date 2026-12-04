import { describe, expect, it } from "vitest";
import { SolidTextureStatistics } from "vsdk/toolkit/common/statistics/SolidTextureStatistics.js";

describe("SolidTextureStatisticsTest", () => {
    it("aggregates and resets", () => {
        // 1. Arrange
        const a = new SolidTextureStatistics();
        a.callsToNoise = 4n;
        a.callsToDNoise = 2n;

        // Action
        const total = new SolidTextureStatistics([a]);

        // Assert
        expect([total.callsToNoise, total.callsToDNoise]).toEqual([4n, 2n]);

        // Action
        total.reset();

        // Assert
        expect([total.callsToNoise, total.callsToDNoise]).toEqual([0n, 0n]);
    });
});
