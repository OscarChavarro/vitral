import { describe, expect, it } from "vitest";
import { MipmapSizes } from "vsdk/toolkit/media/image/MipmapSizes.js";

describe("MipmapSizesTest", () => {
    it("given sides when levels are counted then they end in one pixel", () => {
        expect(MipmapSizes.computeLevelCount(1, 1)).toBe(1);
        expect(MipmapSizes.computeLevelCount(256, 4)).toBe(9);
        expect(MipmapSizes.computeLevelCount(3, 300)).toBe(9);
        expect(MipmapSizes.computeSide(300, 2)).toBe(75);
        expect(MipmapSizes.computeSide(3, 5)).toBe(1);
        expect(MipmapSizes.isPowerOfTwo(64)).toBe(true);
        expect(MipmapSizes.isPowerOfTwo(96)).toBe(false);
        expect(MipmapSizes.isPowerOfTwo(0)).toBe(false);
    });
});
