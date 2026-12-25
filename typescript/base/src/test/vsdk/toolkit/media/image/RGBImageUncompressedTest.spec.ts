import { describe, expect, it } from "vitest";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";

describe("RGBImageUncompressedTest", () => {
    it("is converted to an opaque RGBA image", () => {
        // 1. Arrange
        const image = new RGBImageUncompressed();
        image.init(2, 1);
        image.putPixel(1, 0, 10, 20, 30);

        // Action
        const converted = image.cloneToRgba();

        // Assert
        const pixel = converted.getPixel(1, 0);
        expect([pixel.getR(), pixel.getG(), pixel.getB(), pixel.getA() & 0xff]).toEqual([10, 20, 30, 255]);
    });
});
