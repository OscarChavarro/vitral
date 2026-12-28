import { describe, expect, it } from "vitest";
import { HalfFloatMipmaps } from "vsdk/toolkit/media/image/HalfFloatMipmaps.js";
import { RGBAImageHDRUncompressed } from "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.js";

describe("HalfFloatMipmapsTest", () => {
    it("given all the numbers when decoded and encoded then they are the same", () => {
        const different: number[] = [];
        for (let i = 0; i < 0x10000; i++) {
            // The ones from 0x7c00 on are not finite numbers
            if ((i & 0x7fff) < 0x7c00 && HalfFloatMipmaps.encode(HalfFloatMipmaps.decode(i)) !== i) {
                different.push(i);
            }
        }
        expect(different).toEqual([]);
        expect(HalfFloatMipmaps.decode(HalfFloatMipmaps.ONE)).toBe(1);
        expect(HalfFloatMipmaps.decode(0xc000)).toBe(-2);
        expect(HalfFloatMipmaps.encode(65504)).toBe(0x7bff);
        expect(HalfFloatMipmaps.encode(1.0e6)).toBe(0x7c00);
    });

    it("given two rows of values when halved then the pixel is their mean", () => {
        // 1. Arrange
        const image = new RGBAImageHDRUncompressed();
        image.allocate(3, 2);
        for (let i = 0; i < 24; i++) {
            image.getRawImageDirectBuffer()[i] = HalfFloatMipmaps.encode(i < 12 ? 1 : 2);
        }

        // Action
        const half = HalfFloatMipmaps.createHalf(image);

        // Assert
        expect(half.getXSize()).toBe(1);
        expect(half.getYSize()).toBe(1);
        for (let i = 0; i < RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL; i++) {
            expect(HalfFloatMipmaps.decode(half.getRawImageDirectBuffer()[i]!)).toBe(1.5);
        }
    });
});
