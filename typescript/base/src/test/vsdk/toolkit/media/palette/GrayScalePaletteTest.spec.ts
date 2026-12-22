import { describe, expect, it } from "vitest";
import { GrayScalePalette } from "vsdk/toolkit/media/palette/GrayScalePalette.js";

describe("GrayScalePaletteTest", () => {
    it("finds every one of its own colors", () => {
        // 1. Arrange
        const palette = new GrayScalePalette();

        for (let i = 0; i < 256; i++) {
            // Action
            const index = palette.selectNearestIndexToRgb(palette.getColorAt(i)!);

            // Assert
            expect(index).toBe(i);
        }
    });
});
