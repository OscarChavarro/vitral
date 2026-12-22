import { describe, expect, it } from "vitest";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";

/** Black and red on the top row, green and white on the bottom one */
function createImage(): RGBImageUncompressed {
    const image = new RGBImageUncompressed();
    image.init(2, 2);
    image.putPixel(1, 0, -1, 0, 0);
    image.putPixel(0, 1, 0, -1, 0);
    image.putPixel(1, 1, -1, -1, -1);
    return image;
}

describe("ImageTest", () => {
    // Each pixel covers the same part of [0, 1)
    it.each([
        [0.49, 0.49, [0, 0, 0]],
        [0.51, 0, [1, 0, 0]],
        [0.9, 0.49, [1, 0, 0]],
        [0, 0.9, [0, 1, 0]],
        [0.99, 0.99, [1, 1, 1]],
        [-0.1, 0.2, [1, 0, 0]],
        [-1e-18, -1e-18, [1, 1, 1]],
    ])("reaches every pixel with the nearest color at (%d, %d)", (x, y, expected) => {
        // Action
        const color = createImage().getColorRgbNearest(x, y);

        // Assert
        expect([color.r(), color.g(), color.b()]).toEqual(expected);
    });

    // The fractional part of -1e-18 is rounded to 1, the place of the first pixel
    it("gives the first pixel at a tiny negative position", () => {
        // 1. Arrange
        const image = createImage();
        image.putPixel(0, 0, -1, 51, 0);

        // Action
        const color = image.getColorRgbBiLinear(-1e-18, -1e-18);

        // Assert
        expect(color.r()).toBeCloseTo(1, 12);
        expect(color.g()).toBeCloseTo(0.2, 12);
        expect(color.b()).toBeCloseTo(0, 12);
    });
});
