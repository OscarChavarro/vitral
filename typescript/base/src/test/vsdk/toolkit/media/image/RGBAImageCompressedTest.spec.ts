// Port of java/base/src/test/vsdk/toolkit/media/image/RGBAImageCompressedTest.java
import { describe, expect, it } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { RGBAImageCompressed } from "vsdk/toolkit/media/image/RGBAImageCompressed.js";
import { RGBAPixel } from "vsdk/toolkit/media/image/RGBAPixel.js";
import { RGBPixel } from "vsdk/toolkit/media/image/RGBPixel.js";

const BLOCK: Int8Array = new Int8Array([1, 2, 3, 4, 5, 6, 7, 8]);

/**
@return a DXT1 block of colors c0 and c1 (RGB 565), with the given 2 bit
indexes for its first and second rows, the rest 0
*/
function dxt1Block(c0: number, c1: number, firstRow: number, secondRow: number): Int8Array {
    // Int8Array stores wrap as Java's (byte) casts do
    return new Int8Array([c0 & 0xff, c0 >> 8, c1 & 0xff, c1 >> 8, firstRow, secondRow, 0, 0]);
}

function pixel(rgba: Int8Array, i: number): number[] {
    return [rgba[4 * i]! & 0xff, rgba[4 * i + 1]! & 0xff, rgba[4 * i + 2]! & 0xff, rgba[4 * i + 3]! & 0xff];
}

describe("RGBAImageCompressedTest", () => {
    /**
    S3TC formats: blocks of 4 x 4 pixels, of 8 bytes in DXT1 and 16 bytes in
    DXT3 and DXT5; incomplete blocks are stored complete.
    */
    it.each([
        [256, 256, 1, 32768],
        [256, 256, 3, 65536],
        [256, 256, 5, 65536],
        [1, 1, 1, 8],
        [4, 4, 5, 16],
        [5, 4, 1, 16],
        [5, 9, 3, 96],
        [16, 16, 0, 0],
    ])(
        "given_sizeAndFormat_when_calculateTopLevelDataSize_then_blocksAreCounted(%i, %i, %i, %i)",
        (width, height, format, expected) => {
            // Action
            const size = RGBAImageCompressed.calculateTopLevelDataSize(width, height, format);

            // Assert
            expect(size).toBe(expected);
        },
    );

    it("given_compressedData_when_initialized_then_anIndependentCopyIsKept", () => {
        // 1. Arrange
        const image = new RGBAImageCompressed();
        const source = BLOCK.slice();

        // Action
        const isInitialized = image.initCompressed(4, 3, RGBAImageCompressed.COMPRESSION_DXT1, source);
        source[0] = 99;

        // Assert
        expect(isInitialized).toBe(true);
        expect(image.getXSize()).toBe(4);
        expect(image.getYSize()).toBe(3);
        expect(image.getCompressionFormat()).toBe(RGBAImageCompressed.COMPRESSION_DXT1);
        expect(image.getCompressedDataSize()).toBe(8);
        expect(Array.from(image.getRawImage()!)).toEqual(Array.from(BLOCK));
        // The direct buffer has no read position here (see RGBAImageCompressed)
        expect(Array.from(image.getRawImageDirectBuffer()!)).toEqual(Array.from(BLOCK));
        expect(image.getSizeInBytes() - new RGBAImageCompressed().getSizeInBytes()).toBe(8);
    });

    it.each([
        [0, 4, 8],
        [4, -1, 8],
        [4, 4, -1],
        [4, 4, 7],
        [8, 4, 8],
    ])("given_invalidData_when_initialized_then_theImageIsLeftEmpty(%i, %i, %i)", (width, height, dataSize) => {
        // 1. Arrange
        const image = new RGBAImageCompressed();
        image.setRawImage(4, 4, RGBAImageCompressed.COMPRESSION_DXT1, BLOCK);

        // Action
        const isInitialized = image.initCompressed(
            width,
            height,
            RGBAImageCompressed.COMPRESSION_DXT1,
            dataSize < 0 ? null : new Int8Array(dataSize),
        );

        // Assert
        expect(isInitialized).toBe(false);
        expect(image.getXSize()).toBe(0);
        expect(image.getYSize()).toBe(0);
        expect(image.getRawImage()).toBeNull();
        expect(image.getCompressedDataSize()).toBe(0);
        expect(image.getCompressionFormat()).toBe(RGBAImageCompressed.COMPRESSION_UNKNOWN);
    });

    it("given_compressedImage_when_cloned_then_theCopySurvivesTheOriginal", () => {
        // 1. Arrange
        const image = new RGBAImageCompressed();
        image.setRawImage(2, 4, RGBAImageCompressed.COMPRESSION_DXT1, BLOCK);

        // Action
        const copy = image.clone();
        image.dettach();

        // Assert
        expect(image.getRawImage()).toBeNull();
        expect(Array.from(copy.getRawImage()!)).toEqual(Array.from(BLOCK));
        expect(copy.getXSize()).toBe(2);
        expect(copy.getCompressionFormat()).toBe(RGBAImageCompressed.COMPRESSION_DXT1);
    });

    it("given_sizeWithoutData_when_initNoFill_then_thereAreNoBlocks", () => {
        // 1. Arrange
        const image = new RGBAImageCompressed();
        image.setRawImage(4, 4, RGBAImageCompressed.COMPRESSION_DXT1, BLOCK);

        // Action
        const isInitialized = image.initNoFill(64, 32);

        // Assert
        expect(isInitialized).toBe(true);
        expect(image.getXSize()).toBe(64);
        expect(image.getYSize()).toBe(32);
        expect(image.getRawImage()).toHaveLength(0);
        expect(image.getCompressedDataSize()).toBe(0);
    });

    const pixelOperations: [string, (image: RGBAImageCompressed) => unknown][] = [
        ["putPixel(rgb)", (image) => image.putPixel(0, 0, 0, 0, 0)],
        ["putPixel(rgba)", (image) => image.putPixel(0, 0, 0, 0, 0, 0)],
        ["putPixel(RGBAPixel)", (image) => image.putPixel(0, 0, new RGBAPixel())],
        ["putPixelRgb", (image) => image.putPixelRgb(0, 0, new RGBPixel())],
        ["getPixel", (image) => image.getPixel(0, 0)],
        ["getPixelRgb", (image) => image.getPixelRgb(0, 0)],
        ["getPixelRgb(RGBPixel)", (image) => image.getPixelRgb(0, 0, new RGBPixel())],
        ["getPixelRgba", (image) => image.getPixelRgba(0, 0, new RGBAPixel())],
    ];

    it.each(pixelOperations)(
        "given_compressedImage_when_pixelIsAccessed_then_itIsNotSupported(%s)",
        (_name, operation) => {
            // 1. Arrange
            const image = new RGBAImageCompressed();
            image.setRawImage(4, 4, RGBAImageCompressed.COMPRESSION_DXT1, BLOCK);

            // Action / Assert
            expect(() => operation(image)).toThrow(VSDKFatalException);
            expect(() => operation(image)).toThrow("not implemented for RGBAImageCompressed");
            expect(Array.from(image.getRawImage()!)).toEqual(Array.from(BLOCK));
        },
    );

    it("given_opaqueDxt1Block_when_decompressed_then_fourColorsInterpolatedInThirds", () => {
        // 1. Arrange
        const image = new RGBAImageCompressed();
        // Indexes of the first four pixels: 0, 1, 2, 3
        image.initCompressed(4, 4, RGBAImageCompressed.COMPRESSION_DXT1, dxt1Block(0xf800, 0x001f, 0xe4, 0));

        // Action
        const rgba = image.decompressToRgba()!;

        // Assert
        expect(rgba).toHaveLength(4 * 4 * 4);
        expect(pixel(rgba, 0)).toEqual([255, 0, 0, 255]);
        expect(pixel(rgba, 1)).toEqual([0, 0, 255, 255]);
        expect(pixel(rgba, 2)).toEqual([170, 0, 85, 255]);
        expect(pixel(rgba, 3)).toEqual([85, 0, 170, 255]);
        expect(pixel(rgba, 15)).toEqual([255, 0, 0, 255]);
    });

    it("given_dxt1BlockWithTransparency_when_decompressed_then_halfwayAndTransparentBlack", () => {
        // 1. Arrange
        const image = new RGBAImageCompressed();
        image.initCompressed(2, 2, RGBAImageCompressed.COMPRESSION_DXT1, dxt1Block(0x001f, 0xf800, 0x04, 0x0e));

        // Action
        const rgba = image.decompressToRgba()!;

        // Assert
        // A 2 x 2 image takes the upper left pixels of the block
        expect(rgba).toHaveLength(2 * 2 * 4);
        expect(pixel(rgba, 0)).toEqual([0, 0, 255, 255]);
        expect(pixel(rgba, 1)).toEqual([255, 0, 0, 255]);
        expect(pixel(rgba, 2)).toEqual([127, 0, 127, 255]);
        expect(pixel(rgba, 3)).toEqual([0, 0, 0, 0]);
    });

    it("given_dxt3Block_when_decompressed_then_explicitFourBitAlpha", () => {
        // 1. Arrange
        const block = new Int8Array(16);
        block[0] = 0x0f;
        block.set(dxt1Block(0xf800, 0x001f, 0, 0), 8);
        const image = new RGBAImageCompressed();
        image.initCompressed(4, 4, RGBAImageCompressed.COMPRESSION_DXT3, block);

        // Action
        const rgba = image.decompressToRgba()!;

        // Assert
        expect(pixel(rgba, 0)).toEqual([255, 0, 0, 255]);
        expect(pixel(rgba, 1)).toEqual([255, 0, 0, 0]);
    });

    it("given_dxt5Block_when_decompressed_then_interpolatedAlpha", () => {
        // 1. Arrange
        const block = new Int8Array(16);
        block[0] = 200;
        block[1] = 100;
        // Alpha indexes of the first two pixels: 1, 2
        block[2] = 0x11;
        block.set(dxt1Block(0xf800, 0x001f, 0, 0), 8);
        const image = new RGBAImageCompressed();
        image.initCompressed(4, 4, RGBAImageCompressed.COMPRESSION_DXT5, block);

        // Action
        const rgba = image.decompressToRgba()!;

        // Assert
        expect(pixel(rgba, 0)[3]).toBe(100);
        expect(pixel(rgba, 1)[3]).toBe(Math.trunc((6 * 200 + 100) / 7));
        expect(pixel(rgba, 2)[3]).toBe(200);
    });

    it("given_unknownFormat_when_decompressed_then_isNull", () => {
        // 1. Arrange
        const image = new RGBAImageCompressed();
        image.initCompressed(4, 4, RGBAImageCompressed.COMPRESSION_UNKNOWN, BLOCK);

        // Action
        const rgba = image.decompressToRgba();

        // Assert
        expect(rgba).toBeNull();
    });
});
