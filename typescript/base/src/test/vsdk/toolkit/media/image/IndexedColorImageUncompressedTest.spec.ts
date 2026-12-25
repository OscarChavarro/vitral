import { describe, expect, it } from "vitest";
import { Image } from "vsdk/toolkit/media/image/Image.js";
import { IndexedColorImageUncompressed } from "vsdk/toolkit/media/image/IndexedColorImageUncompressed.js";
import { RGBColorPalette } from "vsdk/toolkit/media/palette/RGBColorPalette.js";

function levels(image: Image, x: number, y: number): number[] {
    const pixel = image.getPixelRgb(x, y);
    return [pixel.getR() & 0xff, pixel.getG() & 0xff, pixel.getB() & 0xff];
}

describe("IndexedColorImageUncompressedTest", () => {
    it("selects the color of a small palette with the index", () => {
        // 1. Arrange
        const palette = new RGBColorPalette();
        palette.init(0);
        palette.addColor(1, 0, 0);
        palette.addColor(0, 1, 0);
        palette.addColor(0, 0, 1);
        const image = new IndexedColorImageUncompressed(palette);
        image.init(4, 1);

        // Action
        [0, 1, 2, 200].forEach((index, x) => image.putPixel(x, 0, index));

        // Assert
        expect(levels(image, 0, 0)).toEqual([255, 0, 0]);
        expect(levels(image, 1, 0)).toEqual([0, 255, 0]);
        expect(levels(image, 2, 0)).toEqual([0, 0, 255]);
        // There is no color 200: the last one is used
        expect(levels(image, 3, 0)).toEqual([0, 0, 255]);
    });

    it("reads every gray level exactly", () => {
        // 1. Arrange
        const image = new IndexedColorImageUncompressed();
        image.init(1, 1);

        for (let i = 0; i < 256; i++) {
            // Action
            image.putPixel(0, 0, i);

            // Assert
            expect(levels(image, 0, 0)).toEqual([i, i, i]);
        }
    });
});
