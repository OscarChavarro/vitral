import { Image } from "./Image.js";
import { GrayScalePalette } from "../palette/GrayScalePalette.js";
import { IndexedColorImageUncompressed } from "./IndexedColorImageUncompressed.js";
import { GrayAlphaImageUncompressed } from "./GrayAlphaImageUncompressed.js";
import { RGBImageUncompressed } from "./RGBImageUncompressed.js";
import { RGBAImageUncompressed } from "./RGBAImageUncompressed.js";
import { RGBAImageCompressed } from "./RGBAImageCompressed.js";

/** What is done with the fraction of a mean. */
export enum Rounding {
    DOWN,
    NEAREST,
}

/**
Reorderings and reductions of images that become textures. The given image
is never changed, except by `reverseRows`.

The operations over any `Image` work on its buffer of bytes
(`Image.getRawImageDirectBuffer`), so they are for the images that have one:
`IndexedColorImageUncompressed` (whose indices are taken as gray levels),
`GrayAlphaImageUncompressed`, `RGBImageUncompressed` and
`RGBAImageUncompressed`.
*/
export class ImageOperations {
    public static readonly Rounding = Rounding;

    /**
    @param bytes 1 for gray levels (with a `GrayScalePalette`), 2 for gray and
    alpha, 3 for red, green and blue, 4 with alpha too
    @return an image of that kind, whose pixels are zero
    */
    /// OWN (return): new object, or null for other numbers of bytes; the caller holds it.
    public static createImage(bytes: number, width: number, height: number): Image | null {
        let image: Image;
        switch (bytes) {
            case 1:
                image = new IndexedColorImageUncompressed(new GrayScalePalette());
                break;
            case 2:
                image = new GrayAlphaImageUncompressed();
                break;
            case 3:
                image = new RGBImageUncompressed();
                break;
            case 4:
                image = new RGBAImageUncompressed();
                break;
            default:
                return null;
        }
        return image.init(width, height) ? image : null;
    }

    /** The top row of the image becomes the bottom one. */
    /// BORROW: `image`: valid during the call.
    public static reverseRows(image: Image): void {
        const pixels = image.getRawImageDirectBuffer();
        const stride = image.getXSize() * image.getBytesPerPixel(),
            height = image.getYSize();
        if (!pixels || !stride) return;
        for (let y = 0; y < Math.floor(height / 2); y++) {
            const first = y * stride,
                last = (height - 1 - y) * stride;
            const row = pixels.slice(first, first + stride);
            pixels.copyWithin(first, last, last + stride);
            pixels.set(row, last);
        }
    }

    /** A copy of the image whose top row is the bottom one of the given one. */
    /// BORROW: `image`: valid during the call.
    /// OWN (return): new object, or null if the image has no array of bytes; the caller holds it.
    public static createReversed(image: Image): Image | null {
        const source = image.getRawImageDirectBuffer();
        if (!source) return null;
        const width = image.getXSize(),
            height = image.getYSize(),
            bytes = image.getBytesPerPixel();
        const result = this.createImage(bytes, width, height);
        if (!result) return null;
        const target = result.getRawImageDirectBuffer()!;
        const stride = width * bytes;
        for (let y = 0; y < height; y++) {
            target.set(source.subarray(y * stride, (y + 1) * stride), (height - 1 - y) * stride);
        }
        return result;
    }

    /** The top row becomes the bottom one. */
    /// BORROW: `image`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static flipVertically(image: RGBAImageUncompressed): RGBAImageUncompressed {
        return this.createReversed(image) as RGBAImageUncompressed;
    }

    /** The first column becomes the last one. */
    /// BORROW: `image`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static flipHorizontally(image: RGBAImageUncompressed): RGBAImageUncompressed {
        const width = image.getXSize(),
            height = image.getYSize();
        const result = new RGBAImageUncompressed();
        result.initNoFill(width, height);
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) result.putPixel(width - 1 - x, y, image.getPixel(x, y));
        }
        return result;
    }

    /**
    The next level of a mipmap: each pixel is the mean, rounded down, of the
    four it covers (of two, when a side of the image is already 1).
    */
    /// BORROW: `image`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static halve(image: RGBAImageUncompressed): RGBAImageUncompressed;
    /**
    The same, for any image with an array of bytes. When a side is odd, its
    last row in memory, or its last column, is not used.
    @return an image of the same kind
    */
    /// BORROW: `image`: valid during the call.
    /// OWN (return): new object, or null if the image has no array of bytes; the caller holds it.
    public static halve(image: Image, rounding: Rounding): Image | null;
    public static halve(image: Image, rounding = Rounding.DOWN): Image | null {
        const source = image.getRawImageDirectBuffer();
        if (!source) return null;
        const width = image.getXSize(),
            height = image.getYSize(),
            bytes = image.getBytesPerPixel();
        const result = this.createImage(bytes, Math.max(1, width >> 1), Math.max(1, height >> 1));
        if (!result) return null;
        const target = result.getRawImageDirectBuffer()!;
        const dx = width > 1 ? bytes : 0,
            dy = height > 1 ? width * bytes : 0;
        const extra = rounding === Rounding.NEAREST ? 2 : 0;
        let output = 0;
        for (let y = 0; y < result.getYSize(); y++) {
            for (let x = 0; x < result.getXSize(); x++) {
                for (let c = 0; c < bytes; c++) {
                    const i = (2 * y * width + 2 * x) * bytes + c;
                    const sum = source[i]! + source[i + dx]! + source[i + dy]! + source[i + dx + dy]!;
                    target[output++] = Math.trunc((sum + extra) / 4);
                }
            }
        }
        return result;
    }

    /**
    The pixels of a compressed image, with its first row at the start of the
    memory: textures made of both have the same coordinates.
    */
    /// BORROW: `image`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static decompress(image: RGBAImageCompressed): RGBAImageUncompressed {
        const pixels = image.decompressToRgba();
        /// OWN: returned to the caller.
        const result = new RGBAImageUncompressed();
        if (pixels !== null && pixels.length > 0) {
            result.setRawImage(image.getXSize(), image.getYSize(), pixels);
        }
        return result;
    }
}
