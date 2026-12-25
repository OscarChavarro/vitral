import { describe, expect, it } from "vitest";
import { Image } from "vsdk/toolkit/media/image/Image.js";
import { RGBColorPalette } from "vsdk/toolkit/media/palette/RGBColorPalette.js";
import { ZBuffer } from "vsdk/toolkit/media/image/ZBuffer.js";

function levels(image: Image, x: number, y: number): number[] {
    const pixel = image.getPixelRgb(x, y);
    return [pixel.getR() & 0xff, pixel.getG() & 0xff, pixel.getB() & 0xff];
}

describe("ZBufferTest", () => {
    it("exports the full intensity without overflowing to black", () => {
        // 1. Arrange
        const buffer = new ZBuffer(3, 1);
        buffer.setZ(1, 0, 1);
        buffer.setZ(2, 0, 1.5);
        // From black at depth 0 to white at depth 1
        const palette = new RGBColorPalette();
        palette.init(2);

        // Action
        const opaque = buffer.exportRGBImage(palette);
        const withAlpha = buffer.exportRGBAImage(palette);

        // Assert
        expect(levels(opaque, 0, 0)).toEqual([0, 0, 0]);
        expect(levels(opaque, 1, 0)).toEqual([255, 255, 255]);
        expect(levels(opaque, 2, 0)).toEqual([255, 255, 255]);
        expect(levels(withAlpha, 1, 0)).toEqual([255, 255, 255]);
    });
});
