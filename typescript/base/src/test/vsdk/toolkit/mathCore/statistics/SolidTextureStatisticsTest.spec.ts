import { describe, expect, it } from "vitest";
import { SolidTextureStatistics } from "vsdk/toolkit/mathCore/statistics/SolidTextureStatistics.js";

describe("SolidTextureStatisticsTest", () => {
    it("aggregates and resets", () => {
        // 1. Arrange
        const a = new SolidTextureStatistics();
        a.setCallsToNoise(4n);
        a.setCallsToDNoise(2n);

        // Action
        const total = new SolidTextureStatistics([a]);

        // Assert
        expect([total.getCallsToNoise(), total.getCallsToDNoise()]).toEqual([4n, 2n]);

        // Action
        total.reset();

        // Assert
        expect([total.getCallsToNoise(), total.getCallsToDNoise()]).toEqual([0n, 0n]);
    });
});
