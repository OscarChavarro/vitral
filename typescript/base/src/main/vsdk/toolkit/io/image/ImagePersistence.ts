import { InputStream } from "../../../../java/io/InputStream.js";
import { Throwable } from "../../../../java/lang/Throwable.js";
import { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { RGBAImageUncompressed } from "../../media/image/RGBAImageUncompressed.js";
import { OutputStream } from "../../../../java/io/OutputStream.js";
import { ByteArrayOutputStream } from "../../../../java/io/ByteArrayOutputStream.js";
import { VSDK } from "../../common/VSDK.js";
import { Logger } from "../../common/logging/Logger.js";
import { Image } from "../../media/image/Image.js";
import { RGBPixel } from "../../media/image/RGBPixel.js";
import { RGBAImageCompressed } from "../../media/image/RGBAImageCompressed.js";
import { ImageNotRecognizedException } from "./ImageNotRecognizedException.js";
import { ImagePersistenceHelper } from "./ImagePersistenceHelper.js";
import { ImagePersistencePng } from "./ImagePersistencePng.js";
import { ImagePersistenceSGI } from "./ImagePersistenceSGI.js";
import { ImagePersistenceRgbe } from "./ImagePersistenceRgbe.js";
import { RGBImageFloatUncompressed } from "../../media/image/RGBImageFloatUncompressed.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { JavaArray } from "../../../../java/lang/JavaArray.js";
import { IndexedColorImageUncompressed } from "../../media/image/IndexedColorImageUncompressed.js";

/**
Platform-neutral half of `vsdk.toolkit.io.image.ImagePersistence`: the
operations that produce or consume image bytes in memory, with no file system
involved, so that a browser frontend can compute an image and hand the bytes to
a remote service.

Two deliberate departures from the Java original:

  - Java resolves its helpers reflectively, by class name, inside
    `initHelpers`. There is no class loader here, so the pure in-memory PNG
    helper is registered by this package, and a runtime that brings its own
    codec installs it through {@link registerHelper} when its package is
    imported.
  - The `java.io.File` flavors (`exportPNG(File, Image)`,
    `exportPPM(File, Image)`, `exportRGBE(File, RGBImageFloatUncompressed)`,
    `importRGBE(File)` and the importers) live in the `@vitral/fs`
    subclass of this class, because only a runtime with a file system can
    offer them.

The PPM writer is a literal port and is implemented here by hand, with no
third-party code, exactly as the Java and C++ ports do for that format.
*/
export class ImagePersistence extends FilePersistenceElement {
    private static nativeWarningGiven = false;
    /// OWN: helpers made on the first use; live as long as the program
    private static helpers: ImagePersistenceHelper[] | null = null;

    public static initHelpers(): void {
        if (ImagePersistence.helpers === null) {
            ImagePersistence.helpers = [];
            // Call order reflects prefered order. Runtime-specific helpers
            // register themselves when their package is imported.
            ImagePersistence.helpers.push(new ImagePersistencePng());
        }
    }

    /// OWN: `h`: ownership passes to `helpers`; lives as long as the program
    public static registerHelper(h: ImagePersistenceHelper): void {
        ImagePersistence.initHelpers();
        ImagePersistence.helpers!.push(h);
    }

    protected static getHelpers(): ImagePersistenceHelper[] {
        ImagePersistence.initHelpers();
        return ImagePersistence.helpers!;
    }

    /**
    Tells whether `exportPNG` can write PNG images: true when a helper
    supports PNG export (`pngExportSupported`), false when `exportPNG` would
    only report that no helper is available.
    @return true if PNG export is available
    */
    public static isPngExportAvailable(): boolean {
        const helpers = ImagePersistence.getHelpers();
        for (let i = 0; i < helpers.length; i++) {
            if (helpers[i]!.pngExportSupported()) {
                return true;
            }
        }
        return false;
    }

    /**
    Java's private `createNotAvailableImageRGBA`; protected here because the
    `@vitral/fs` subclass holds the file importers that use it.
    */
    /// OWN (return): new object; the caller owns it
    protected static createNotAvailableImageRGBA(): RGBAImageUncompressed {
        /// OWN: returned to the caller
        let data: RGBAImageUncompressed;
        data = new RGBAImageUncompressed();
        data.init(256, 256);
        data.createTestPattern();
        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, returning test RGBA image",
        );
        return data;
    }

    /** Java's private `createNotAvailableImageRGB` (see `createNotAvailableImageRGBA`). */
    /// OWN (return): new object; the caller owns it
    protected static createNotAvailableImageRGB(): RGBImageUncompressed {
        /// OWN: returned to the caller
        let data: RGBImageUncompressed;
        data = new RGBImageUncompressed();
        data.init(256, 256);
        data.createTestPattern();
        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, returning test RGB image",
        );
        return data;
    }

    /** Java's private `createNotAvailableImageIndexedColor` (see `createNotAvailableImageRGBA`). */
    /// OWN (return): new object; the caller owns it
    protected static createNotAvailableImageIndexedColor(): IndexedColorImageUncompressed {
        /// OWN: returned to the caller
        let data: IndexedColorImageUncompressed;
        data = new IndexedColorImageUncompressed();
        data.init(256, 256);
        data.createTestPattern();
        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, returning test IndexedColor image",
        );
        return data;
    }

    /// OWN (return): new object; the caller owns it
    public static importRGB(is: InputStream): RGBImageUncompressed {
        try {
            const helpers = ImagePersistence.getHelpers();
            let i: number;
            for (i = 0; i < helpers.length; i++) {
                if (helpers[i]!.rgbFormatFromInputStreamSupported("*")) {
                    return helpers[i]!.importRGB(is);
                }
            }
        } catch {
            // Java ignores the exception
        }
        return ImagePersistence.createNotAvailableImageRGB();
    }

    /// OWN (return): new object; the caller owns it
    public static importRGBA(is: InputStream): RGBAImageUncompressed {
        try {
            const helpers = ImagePersistence.getHelpers();
            let i: number;
            for (i = 0; i < helpers.length; i++) {
                if (helpers[i]!.rgbaFormatFromInputStreamSupported("*")) {
                    return helpers[i]!.importRGBA(is);
                }
            }
        } catch (e) {
            Logger.reportMessageWithException(
                null,
                VSDK.FATAL_ERROR,
                "ImagePersistence.importRGBA",
                "INPUT ERROR: ",
                e as Throwable,
            );
        }
        return ImagePersistence.createNotAvailableImageRGBA();
    }

    /**
    Java's private `transferPixels`, which no Java method calls: copies packed
    `0xAARRGGBB` integers into RGB or RGBA bytes.
    */
    protected static transferPixels(ori: Int32Array, dest: Int8Array, w: number, h: number, pixelDepth: number): void {
        let bPos = 0;
        for (let i = 0; i < Math.imul(w, h); i++) {
            dest[bPos] = ori[i]! >> 16;
            bPos++;
            dest[bPos] = ori[i]! >> 8;
            bPos++;
            dest[bPos] = ori[i]!;
            bPos++;
            if (pixelDepth === 32) {
                dest[bPos] = ori[i]! >> 24;
                bPos++;
            }
        }
    }

    /// BORROW: `imgRef`: valid during the call
    public static exportJPG(os: OutputStream, imgRef: Image): void {
        /// BORROW: result of `ImagePersistence.jpgHelper`; valid in this function
        const helperRef = ImagePersistence.jpgHelper();
        if (helperRef === null) {
            ImagePersistence.reportMissingHelper("JPG");
            return;
        }
        helperRef.exportJPG(os, imgRef);
    }

    /** @return the first helper that writes JPG images, or null if there is none */
    /// BORROW (return): `helperRef`
    protected static jpgHelper(): ImagePersistenceHelper | null {
        /// BORROW: element of `ImagePersistence.getHelpers()`; valid in this function
        for (const helperRef of ImagePersistence.getHelpers()) {
            if (helperRef.jpgExportSupported()) {
                return helperRef;
            }
        }
        return null;
    }

    protected static reportMissingHelper(format: string): void {
        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, not saving " + format + " image",
        );
    }

    /// BORROW: `imgRef`: valid during the call
    public static exportPNG(os: OutputStream, imgRef: Image): void {
        const helpers = ImagePersistence.getHelpers();
        let i: number;
        for (i = 0; i < helpers.length; i++) {
            if (helpers[i]!.pngExportSupported()) {
                helpers[i]!.exportPNG_24bitRgb(os, imgRef);
                return;
            }
        }
        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, not saving PNG image",
        );
    }

    /// BORROW: `imgRef`: valid during the call
    public static exportPNG_24bitRgb(os: OutputStream, imgRef: Image): void {
        const helpers = ImagePersistence.getHelpers();
        let i: number;
        for (i = 0; i < helpers.length; i++) {
            if (helpers[i]!.pngExportSupported()) {
                helpers[i]!.exportPNG_24bitRgb(os, imgRef);
                return;
            }
        }
        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, not saving PNG image",
        );
    }

    /**
    Answers the bytes of the given image encoded as a PNG file, without
    touching any file system. This is the entry point a web frontend uses to
    ship a computed image to a remote service.
    */
    /// BORROW: `imgRef`: valid during the call
    public static exportPNGToByteArray(imgRef: Image): Uint8Array {
        const os = new ByteArrayOutputStream();
        ImagePersistence.exportPNG(os, imgRef);
        return os.toByteArray();
    }

    /**
    This method writes the contents of the specified image in
    PNG format with 8 bits per pixel and a palette (color type 3): the
    indexes of the image and the first 256 colors of its color table.
    Indexes beyond the palette take its last color, as in getPixelRgb.
    No helper is needed: this package writes it.
    @param os
    @param imgRef
    @return true if export was successful, false otherwise (also for an
    image without pixels or without colors)
    */
    /// BORROW: `imgRef`: valid during the call
    public static exportPNG_8bitIndexed(os: OutputStream, imgRef: IndexedColorImageUncompressed | null): boolean {
        if (imgRef === null) {
            return false;
        }
        const png = ImagePersistencePng.encodeIndexed8(imgRef);
        if (png === null) {
            return false;
        }
        try {
            os.writeBytes(png, 0, png.length);
            os.flush();
        } catch {
            return false;
        }
        return true;
    }

    /**
    This method writes the contents of the specified image in
    binary RGB PPM format (i.e. P6 PPM sub-format). Returns true if everything
    works fine, false if something fails, like a permission access denied
    or if storage device runs out of space.
    @param os
    @param imgRef
    @return
    */
    /// BORROW: `imgRef`: valid during the call
    public static exportPPM(os: OutputStream, imgRef: Image | null): boolean {
        if (imgRef === null) {
            return false;
        }
        try {
            const line1 = "P6\n";
            const line2 = "# Image generated by VitralSDK (https://github.com/OscarChavarro/vitral)\n";
            const line3 = imgRef.getXSize() + " " + imgRef.getYSize() + "\n";
            const line4 = "255\n";
            let arr: Uint8Array;
            const encoder = new TextEncoder();

            arr = encoder.encode(line1);
            os.writeBytes(arr, 0, arr.length);
            arr = encoder.encode(line2);
            os.writeBytes(arr, 0, arr.length);
            arr = encoder.encode(line3);
            os.writeBytes(arr, 0, arr.length);
            arr = encoder.encode(line4);
            os.writeBytes(arr, 0, arr.length);

            // One row at a time, without allocating a pixel per sample
            const xSize = imgRef.getXSize();
            /// OWN: released at the end of this function
            const row = new Uint8Array(Math.imul(3, xSize));
            /// OWN: released at the end of this function
            const p = new RGBPixel();
            let x: number;
            let y: number;
            for (y = 0; y < imgRef.getYSize(); y++) {
                for (x = 0; x < xSize; x++) {
                    imgRef.getPixelRgb(x, y, p);
                    JavaArray.set(row, Math.imul(3, x), p.getR() & 0xff);
                    JavaArray.set(row, Math.imul(3, x) + 1, p.getG() & 0xff);
                    JavaArray.set(row, Math.imul(3, x) + 2, p.getB() & 0xff);
                }
                os.writeBytes(row, 0, row.length);
            }
        } catch {
            return false;
        }
        return true;
    }

    /**
    Same as exportRGBE over a file, but writing on the given stream, which is
    not closed. The file flavor is in the `@vitral/fs` subclass.
    @param os
    @param imgRef
    @return true if export was successful, false otherwise
    */
    /// BORROW: `imgRef`: valid during the call
    public static exportRGBE(os: OutputStream, imgRef: RGBImageFloatUncompressed | null): boolean {
        try {
            return ImagePersistenceRgbe.exportRgbe(os, imgRef);
        } catch {
            return false;
        }
    }

    /**
    Answers the bytes of the given image encoded as a binary RGB PPM file,
    without touching any file system.
    */
    /// BORROW: `imgRef`: valid during the call
    public static exportPPMToByteArray(imgRef: Image): Uint8Array {
        const os = new ByteArrayOutputStream();
        ImagePersistence.exportPPM(os, imgRef);
        return os.toByteArray();
    }

    /**
    Reads a DXT-compressed DDS file and keeps its blocks compressed, exactly as
    `ImagePersistence.importDDSCompressed(File)` does in Java. The compressed
    blocks are never decoded here: they travel to the GPU as they are.

    Port note: Java receives a `java.io.File`, reads it with
    `Files.readAllBytes`, and reports the offending file inside
    `ImageNotRecognizedException`. Reading the bytes is the only
    file-system-bound step, and DDS parsing itself is pure byte arithmetic, so
    this flavor receives the already-read bytes plus the resource name used for
    the diagnostics. `@vitral/fs` and the browser adapter each supply the
    reading step for their own runtime.

    @param fileData The complete contents of the DDS file
    @param sourceName The name of the read resource, for diagnostics
    @return An RGBAImageCompressed entity holding the compressed blocks
    */
    /**
    Java's `importIndexedColor(File)`, over the bytes of the resource.

    Java first offers the file to every registered helper that claims the
    extension, and then handles `bw` itself through `ImagePersistenceSGI`. The
    helper flavor it offers is the `java.io.File` one, which this
    platform-neutral class does not declare — its helpers speak streams — so
    the helper round belongs to the `@vitral/fs` subclass that owns a file
    system, and what is left here is the `bw` branch itself, which is pure byte
    arithmetic. The extension is taken from `sourceName`, which plays the part
    of Java's `extractExtensionFromFile`.

    @param fileContent The complete contents of the image file
    @param sourceName The name of the read resource, for its extension and for
           diagnostics
    @return An IndexedColorImageUncompressed entity with the read image
    */
    /// OWN (return): new object; the caller owns it
    public static importIndexedColor(fileContent: Uint8Array, sourceName: string): IndexedColorImageUncompressed {
        const type: string = ImagePersistence.extractExtensionFromName(sourceName);
        /// OWN: returned to the caller
        let retImage: IndexedColorImageUncompressed;
        /// OWN: released at the end of this function
        let img: Image | null;

        if (type === "bw") {
            img = ImagePersistenceSGI.readImageSGI(fileContent, sourceName);
            if (img instanceof IndexedColorImageUncompressed) {
                retImage = img;
            } else {
                throw new ImageNotRecognizedException("Convertion needed", sourceName);
            }
            return retImage;
        }
        throw new ImageNotRecognizedException("Image not recognized", sourceName);
    }

    /**
    Java's `FilePersistenceElement.extractExtensionFromFile`, reading the name it
    is given rather than a `java.io.File`. Java tokenizes on `.` with a
    `StringTokenizer` and answers the last token, which is why a name carrying
    no dot answers the whole name and why empty tokens are skipped; the case is
    left as it was found, exactly as Java leaves it.
    */
    public static extractExtensionFromName(sourceName: string): string {
        const tokens: string[] = sourceName.split(".").filter((token) => token.length > 0);
        if (tokens.length < 1) {
            throw new Error("No such element");
        }
        return tokens[tokens.length - 1]!;
    }

    /// OWN (return): new object; the caller owns it
    public static importDDSCompressed(fileData: Uint8Array, sourceName: string | null): RGBAImageCompressed {
        if (fileData.length < 128) {
            throw new ImageNotRecognizedException("DDS file too short", sourceName);
        }
        if (
            fileData[0] !== 0x44 /* 'D' */ ||
            fileData[1] !== 0x44 /* 'D' */ ||
            fileData[2] !== 0x53 /* 'S' */ ||
            fileData[3] !== 0x20 /* ' ' */
        ) {
            throw new ImageNotRecognizedException("DDS signature not recognized", sourceName);
        }

        const headerSize = ImagePersistence.readIntLE(fileData, 4);
        if (headerSize !== 124) {
            throw new ImageNotRecognizedException("DDS header size not recognized", sourceName);
        }

        const height = ImagePersistence.readIntLE(fileData, 12);
        const width = ImagePersistence.readIntLE(fileData, 16);
        const pixelFormatFlags = ImagePersistence.readIntLE(fileData, 80);
        let fourCC: string;
        fourCC = String.fromCharCode(fileData[84]!, fileData[85]!, fileData[86]!, fileData[87]!);

        if ((pixelFormatFlags & 0x04) === 0) {
            throw new ImageNotRecognizedException("DDS file does not use a FourCC compressed format", sourceName);
        }

        const compressionFormat = ImagePersistence.ddsFourCCToCompressionFormat(fourCC);
        if (compressionFormat === RGBAImageCompressed.COMPRESSION_UNKNOWN) {
            throw new ImageNotRecognizedException("DDS compressed format not supported: " + fourCC, sourceName);
        }

        const dataOffset = 128;
        const dataSize = fileData.length - dataOffset;
        let compressedData: Uint8Array;
        compressedData = new Uint8Array(dataSize);
        compressedData.set(fileData.subarray(dataOffset, dataOffset + dataSize), 0);

        /// OWN: returned to the caller
        let image: RGBAImageCompressed;
        image = new RGBAImageCompressed();
        if (!image.initCompressed(width, height, compressionFormat, compressedData)) {
            throw new ImageNotRecognizedException("Could not initialize compressed DDS image", sourceName);
        }
        return image;
    }

    private static ddsFourCCToCompressionFormat(fourCC: string): number {
        if (fourCC === "DXT1") {
            return RGBAImageCompressed.COMPRESSION_DXT1;
        }
        if (fourCC === "DXT3") {
            return RGBAImageCompressed.COMPRESSION_DXT3;
        }
        if (fourCC === "DXT5") {
            return RGBAImageCompressed.COMPRESSION_DXT5;
        }
        return RGBAImageCompressed.COMPRESSION_UNKNOWN;
    }

    /// BORROW: `dataRef`: valid during the call
    private static readIntLE(dataRef: Uint8Array, offset: number): number {
        return (
            (dataRef[offset]! & 0xff) |
            ((dataRef[offset + 1]! & 0xff) << 8) |
            ((dataRef[offset + 2]! & 0xff) << 16) |
            ((dataRef[offset + 3]! & 0xff) << 24)
        );
    }
}
