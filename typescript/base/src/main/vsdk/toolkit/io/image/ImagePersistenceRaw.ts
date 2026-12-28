import { IOException } from "../../../../java/io/IOException.js";
import { Logger } from "../../common/logging/Logger.js";
import { ImageOperations } from "../../media/image/ImageOperations.js";
import type { Image } from "../../media/image/Image.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.image.ImagePersistenceRaw`.

Reads the images without any header (`.raw`): only the bytes of their pixels,
in rows, whose size and kind are known by the one who reads them. The first
row of the file is the top one of the image (y = 0).

The method that opens a `java.io.File` is in the class of the same name of
`@vitral/fs`.
*/
export class ImagePersistenceRaw {
    /**
    @param name of the image, for the message
    @param bytesPerPixel 1 for an `IndexedColorImageUncompressed` of gray levels, 2 for a
    `GrayAlphaImageUncompressed`, 3 for a `RGBImageUncompressed`, 4 for a
    `RGBAImageUncompressed`
    */
    /// BORROW: `elementRef`: valid during the call.
    /// OWN (return): new object, or null if the data have another size (reported to the `Logger`);
    /// the caller holds it.
    public static importImage(
        elementRef: PersistenceElement,
        name: string,
        width: number,
        height: number,
        bytesPerPixel: number,
    ): Image | null {
        const largestSize = 0x7fffffff;
        const expected = width * height * bytesPerPixel;
        const possible = width > 0 && height > 0 && bytesPerPixel >= 1 && bytesPerPixel <= 4 && expected <= largestSize;
        /// OWN: returned to the caller.
        let image: Image | null = null;
        try {
            if (possible && elementRef.length() === expected) {
                const pixels = new Uint8Array(expected);
                elementRef.readBytes(pixels, 0, expected);
                image = ImageOperations.createImage(bytesPerPixel, width, height)!;
                image.getRawImageDirectBuffer()!.set(pixels);
            }
        } catch (error) {
            if (!(error instanceof IOException)) throw error;
            image = null;
        }
        if (image === null) {
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "ImagePersistenceRaw.importImage",
                `It is not an image of ${width} x ${height} pixels of ${bytesPerPixel} bytes: ${name}`,
            );
            return null;
        }
        if (!image.isRawImageFromTop()) {
            ImageOperations.reverseRows(image);
        }
        return image;
    }
}
