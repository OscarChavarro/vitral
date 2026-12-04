import { describe, expect, it, vi } from "vitest";
import { ProgressMonitorConsoleLongFormat } from "vsdk/toolkit/gui/feedback/ProgressMonitorConsoleLongFormat.js";

describe("ProgressMonitorConsoleLongFormatTest", () => {
    it("reports precise progress", () => {
        // 1. Arrange
        // See the note in ProgressMonitorConsoleTest.spec.ts: Java's
        // `System.out.print` maps onto the standard output stream, never onto
        // `console.log`.
        const write = vi.spyOn(process.stdout, "write").mockImplementation(() => true),
            m = new ProgressMonitorConsoleLongFormat();
        m.begin();

        // Action
        for (let i = 1; i <= 50; i++) m.update(0, 50, i);

        // Assert
        expect(m.getCurrentPercent()).toBe(100);

        // Action
        m.end();

        // Assert
        expect(write).toHaveBeenCalledWith(expect.stringContaining("[100.00% of 50]"));
        expect(write).toHaveBeenCalledWith(expect.stringContaining("[100% / Operation finished!] \n"));

        // Clean up
        write.mockRestore();
    });
});
