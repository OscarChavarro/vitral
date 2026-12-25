import { describe, expect, it } from "vitest";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";
import { ImageProcessing } from "vsdk/toolkit/processing/ImageProcessing.js";

describe("ImageProcessingTest", () => {
    // A dimension grows or stays while the other one shrinks, and 49 fractions of
    // 1/49 do not add up to 1
    it.each([
        [2, 8, 4, 4],
        [2, 8, 2, 16],
        [2, 8, 4, 8],
        [8, 2, 4, 4],
        [4, 4, 4, 2],
        [14, 14, 2, 2],
    ])("keeps a constant image of %d x %d resized to %d x %d", (width, height, newWidth, newHeight) => {
        // 1. Arrange
        const input = new RGBImageUncompressed();
        const output = new RGBImageUncompressed();
        input.init(width, height);
        output.init(newWidth, newHeight);
        for (let y = 0; y < height; y++) for (let x = 0; x < width; x++) input.putPixel(x, y, 100, 37, -1);

        // Action
        ImageProcessing.resize(input, output);

        // Assert
        for (let y = 0; y < newHeight; y++) {
            for (let x = 0; x < newWidth; x++) {
                const pixel = output.getPixelRgb(x, y);
                expect([pixel.getR() & 0xff, pixel.getG() & 0xff, pixel.getB() & 0xff]).toEqual([100, 37, 255]);
            }
        }
    });
});
