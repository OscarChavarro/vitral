import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { RGBColorPalette } from "vsdk/toolkit/media/palette/RGBColorPalette.js";

describe("RGBColorPaletteTest", () => {
    it("has exact gray levels", () => {
        // Action
        const palette = new RGBColorPalette();

        // Assert
        for (let i = 0; i < 256; i++) {
            const color = palette.getColorAt(i)!;
            expect([color.r(), color.g(), color.b()]).toEqual([i / 255, i / 255, i / 255]);
        }
    });

    it("gives its only color for every parameter", () => {
        // 1. Arrange
        const green = new ColorRgb(0, 1, 0);
        const palette = new RGBColorPalette();
        palette.init(0);
        palette.addColor(green);

        // Action
        const first = palette.evalLinear(0);
        const last = palette.evalLinear(1);

        // Assert
        expect(first).toEqual(green);
        expect(last).toEqual(green);
    });

    it("has a black level when it is the only one", () => {
        // 1. Arrange
        const palette = new RGBColorPalette();

        // Action
        palette.init(1);

        // Assert
        expect(palette.getColorAt(0)!.r()).toBe(0);
    });
});
