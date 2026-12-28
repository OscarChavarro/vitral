import { describe, expect, it } from "vitest";
import { GrayAlphaImageUncompressed } from "vsdk/toolkit/media/image/GrayAlphaImageUncompressed.js";
import type { Image } from "vsdk/toolkit/media/image/Image.js";
import { ImageOperations, Rounding } from "vsdk/toolkit/media/image/ImageOperations.js";
import type { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";
import { RGBPixel } from "vsdk/toolkit/media/image/RGBPixel.js";

// The images of any number of bytes by pixel, and the reductions that make the
// levels of a mipmap.

/** An image whose bytes in memory are the given ones. */
function createImage(bytesPerPixel: number, width: number, height: number, ...bytes: number[]): Image {
    const image = ImageOperations.createImage(bytesPerPixel, width, height)!;
    image.getRawImageDirectBuffer()!.set(bytes);
    return image;
}

function bytesOf(image: Image | null): number[] {
    return Array.from(image!.getRawImageDirectBuffer()!);
}

describe("ImageOperationsTest", () => {
    it("given each number of bytes when createImage then its kind has that number and zeros", () => {
        for (let bytesPerPixel = 1; bytesPerPixel <= 4; bytesPerPixel++) {
            // Action
            const image = ImageOperations.createImage(bytesPerPixel, 3, 2)!;

            // Assert
            expect(image).not.toBeNull();
            expect(image.getXSize()).toBe(3);
            expect(image.getYSize()).toBe(2);
            expect(image.getBytesPerPixel()).toBe(bytesPerPixel);
            expect(image.isRawImageFromTop()).toBe(bytesPerPixel === 1);
            expect(bytesOf(image)).toEqual(new Array(6 * bytesPerPixel).fill(0));
        }
        expect(ImageOperations.createImage(0, 3, 2)).toBeNull();
        expect(ImageOperations.createImage(5, 3, 2)).toBeNull();
    });

    it("given gray and alpha when pixels are put then memory begins with the bottom row", () => {
        // 1. Arrange
        const image = new GrayAlphaImageUncompressed();
        image.init(1, 2);

        // Action
        image.putPixel(0, 0, 10, 20);
        image.putPixel(0, 1, 30, 40);
        const pixel = new RGBPixel();
        image.getPixelRgb(0, 1, pixel);

        // Assert
        expect(bytesOf(image)).toEqual([30, 40, 10, 20]);
        expect(image.getGray(0, 0)).toBe(10);
        expect(image.getAlpha(0, 0)).toBe(20);
        expect([pixel.getR(), pixel.getG(), pixel.getB()]).toEqual([30, 30, 30]);
    });

    it("given three rows when reversed then the middle one stays", () => {
        // 1. Arrange
        const image = createImage(2, 1, 3, 1, 2, 3, 4, 5, 6);

        // Action
        const reversed = ImageOperations.createReversed(image);
        ImageOperations.reverseRows(image);

        // Assert
        expect(bytesOf(reversed)).toEqual([5, 6, 3, 4, 1, 2]);
        expect(bytesOf(image)).toEqual(bytesOf(reversed));
    });

    it("given means with fractions when halved then each rounding is applied", () => {
        // 1. Arrange: sums of 6 and 7 in each channel
        const image = createImage(2, 2, 2, 1, 1, 2, 2, 1, 2, 2, 2);

        // Action
        const down = ImageOperations.halve(image, Rounding.DOWN);
        const nearest = ImageOperations.halve(image, Rounding.NEAREST);

        // Assert
        expect(bytesOf(down)).toEqual([1, 1]);
        expect(bytesOf(nearest)).toEqual([2, 2]);
    });

    it("given sides of one or odd when halved then the last row or column is not used", () => {
        // 1. Arrange
        const row = createImage(1, 5, 1, 10, 20, 30, 50, 255);
        const column = createImage(1, 1, 3, 10, 20, 255);

        // Action
        const smallerRow = ImageOperations.halve(row, Rounding.NEAREST)!;
        const smallerColumn = ImageOperations.halve(column, Rounding.NEAREST);

        // Assert
        expect(bytesOf(smallerRow)).toEqual([15, 40]);
        expect(smallerRow.getYSize()).toBe(1);
        expect(bytesOf(smallerColumn)).toEqual([15]);
    });

    it("given rgba when flipped then each direction is reversed alone", () => {
        // 1. Arrange
        const rgba = createImage(4, 2, 1, 1, 2, 3, 4, 5, 6, 7, 8) as RGBAImageUncompressed;

        // Action
        const across = ImageOperations.flipHorizontally(rgba);
        const over = ImageOperations.flipVertically(rgba);

        // Assert
        expect(bytesOf(across)).toEqual([5, 6, 7, 8, 1, 2, 3, 4]);
        expect(bytesOf(over)).toEqual(bytesOf(rgba));
    });
});
