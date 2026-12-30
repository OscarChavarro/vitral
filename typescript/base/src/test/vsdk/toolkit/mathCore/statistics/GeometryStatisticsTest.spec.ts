import { describe, expect, it } from "vitest";
import { GeometryStatistics } from "vsdk/toolkit/mathCore/statistics/GeometryStatistics.js";

describe("GeometryStatisticsTest", () => {
    it("aggregates and resets exact counters", () => {
        // 1. Arrange
        const a = new GeometryStatistics();
        a.incrementRaySphereTests();
        a.incrementRaySphereTests();
        a.incrementRaySphereTestsSucceeded();
        a.incrementRayTriangleTests();
        const b = new GeometryStatistics();

        // Action
        b.incrementRaySphereTests();
        b.incrementRayTriangleTestsSucceeded();
        const total = new GeometryStatistics([a, b]);

        // Assert
        expect(total.getRaySphereTests()).toBe(3n);
        expect(total.getRaySphereTestsSucceeded()).toBe(1n);
        expect(total.getRayTriangleTests()).toBe(1n);
        expect(total.getRayTriangleTestsSucceeded()).toBe(1n);

        // Action
        total.reset();

        // Assert
        expect(total.getRaySphereTests()).toBe(0n);
    });
});
