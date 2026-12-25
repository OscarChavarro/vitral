import { describe, expect, it } from "vitest";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";
import { RGBPixel } from "vsdk/toolkit/media/image/RGBPixel.js";

describe("RGBAImageUncompressedTest", () => {
    it("stores an RGB pixel as opaque", () => {
        // 1. Arrange
        const image = new RGBAImageUncompressed();
        image.init(2, 1);
        const pixel = new RGBPixel();
        pixel.setR(5);

        // Action
        image.putPixelRgb(1, 0, pixel);

        // Assert
        expect(image.getPixel(1, 0).getR()).toBe(5);
        expect(image.getPixel(1, 0).getA() & 0xff).toBe(255);
    });
});
