import { describe, expect, it } from "vitest";
import { ProgressMonitorInRam } from "vsdk/toolkit/gui/feedback/ProgressMonitorInRam.js";

describe("ProgressMonitorInRamTest", () => {
    it("updates progress", () => {
        // 1. Arrange
        const m = new ProgressMonitorInRam();
        m.begin();

        // Action
        m.update(0, 200, 50);

        // Assert
        expect(m.getCurrentPercent()).toBe(25);

        // Action
        m.update(3, 3, 3);

        // Assert
        expect(m.getCurrentPercent()).toBe(25);

        // Action
        m.end();

        // Assert
        expect(m.getCurrentPercent()).toBe(100);
    });
});
