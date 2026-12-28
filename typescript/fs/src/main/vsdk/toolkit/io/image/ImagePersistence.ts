import { ImagePersistenceExr } from "./exr/ImagePersistenceExr.js";
import type { RGBAImageHDRUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageHDRUncompressed";
import { ImagePersistenceDds } from "./dds/ImagePersistenceDds.js";
import { deflateSync } from "node:zlib";
import {
    HudIcon,
    IOException,
    ImagePersistence as ImagePersistenceBase,
    ImagePersistencePng,
    Image,
    Logger,
    VSDK,
    OutputStream,
    BufferedOutputStream,
    BufferedInputStream,
    ImagePersistenceRgbe,
    RGBImageFloatUncompressed,
} from "@vitral/base";
import { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { FileOutputStream } from "../../../../java/io/FileOutputStream.js";
import type { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageUncompressed";
import type { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import { ImagePersistenceRasterImport } from "./ImagePersistenceRasterImport.js";
import { ImagePersistenceFileHelper } from "./ImagePersistenceFileHelper.js";
import { ImagePersistenceTarga } from "./ImagePersistenceTarga.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import { ImageNotRecognizedException } from "@vitral/base/vsdk/toolkit/io/image/ImageNotRecognizedException";
// prettier-ignore
import type {
    IndexedColorImageUncompressed,
} from "@vitral/base/vsdk/toolkit/media/image/IndexedColorImageUncompressed";
import { RGBPixel } from "@vitral/base/vsdk/toolkit/media/image/RGBPixel";

// Java's initHelpers loads ImagePersistenceTarga after the AWT helper
ImagePersistenceBase.registerHelper(new ImagePersistenceTarga());

// Node owns a real DEFLATE implementation, so the platform-neutral PNG writer
// is upgraded from its dependency-free stored-blocks default to true zlib
// compression. The bytes stay a normal PNG either way; only their size changes.
ImagePersistencePng.setDeflater((rawBytes: Uint8Array): Uint8Array => {
    const compressed = deflateSync(rawBytes);
    return new Uint8Array(compressed.buffer, compressed.byteOffset, compressed.byteLength);
});

// `HudIcon` reads its image file the way Java's does, through
// `ImagePersistence.importRGBA(new File(imageFilename))`; a failed read throws,
// as Java's import does, so the icon takes Java's "Image not found" branch.
HudIcon.setImageImporter((imageFilename: string): RGBAImageUncompressed => {
    const image: RGBAImageUncompressed | null = ImagePersistence.importRGBA(new File(imageFilename));
    if (image === null) {
        throw new IOException("Image not recognized: " + imageFilename);
    }
    return image;
});

/**
File-system-bound half of `vsdk.toolkit.io.image.ImagePersistence`.

The encoding itself lives in `@vitral/base`, where a browser frontend can use
it to build image bytes in memory; this subclass only adds the local-file
flavors, which a browser sandbox cannot have. That split is why this class is
not a 1:1 port of the Java original: Java reaches PNG through `javax.imageio`
and the C++ port through `libpng`, whereas here PNG is encoded by Vitral's own
platform-neutral writer and merely compressed by `node:zlib`. Any additional
format that warrants a third-party codec (JPEG, for instance) is to be added as
an NPM dependency of this package, never of `@vitral/base`.

PPM stays hand-written and dependency-free, as in the Java and C++ ports.
*/
export class ImagePersistence extends ImagePersistenceBase {
    /**
    @return the picture, as `ImagePersistenceDds` gives it
    @throws ImageNotRecognizedException instead of its null
    */
    /// OWN: `image`: the caller holds it.
    private static recognized<T extends Image>(image: T | null, inImageFd: File): T {
        if (image === null) {
            throw new ImageNotRecognizedException("Image not recognized", inImageFd.getPath().toString());
        }
        return image;
    }

    /**
    Imports an image whose components are half precision floating point
    numbers: only `.exr` files (see `ImagePersistenceExr`).
    */
    /// OWN (return): new object, or null if it can not be read (reported to the `Logger`); the caller holds it.
    public static override importRGBAHDR(source: Uint8Array, name: string): RGBAImageHDRUncompressed | null;
    public static override importRGBAHDR(file: File): RGBAImageHDRUncompressed | null;
    public static override importRGBAHDR(source: File | Uint8Array, name = "EXR"): RGBAImageHDRUncompressed | null {
        if (source instanceof Uint8Array) return ImagePersistenceBase.importRGBAHDR(source, name);
        if (FilePersistenceElement.extractExtensionFromFile(source) !== "exr") {
            Logger.reportMessage(
                null,
                VSDK.ERROR,
                "ImagePersistence.importRGBAHDR",
                "Not an OpenEXR image: " + source.getPath().toString(),
            );
            return null;
        }
        return ImagePersistenceExr.importRGBAHDR(source);
    }

    /**
    Generic image import that may return compressed or uncompressed images
    depending on format support. The `.dds` images stay compressed, unless
    their file has plain colors (see `ImagePersistenceDds.importImage`). The
    targa images keep the components of their file (see
    `ImagePersistenceTarga.importImage`).
    */
    /// OWN (return): new object; the caller holds it.
    public static importImage(inImageFd: File): Image {
        const type = FilePersistenceElement.extractExtensionFromFile(inImageFd);
        if (type === "dds") {
            return ImagePersistence.recognized(ImagePersistenceDds.importImage(inImageFd), inImageFd);
        }
        const targa = new ImagePersistenceTarga();
        return targa.rgbFormatSupported(type)
            ? targa.importImage(inImageFd)
            : ImagePersistence.importRGB<Image>(inImageFd);
    }

    private static fileHelpers(): ImagePersistenceFileHelper[] {
        return ImagePersistence.getHelpers().filter(
            (h): h is ImagePersistenceFileHelper => h instanceof ImagePersistenceFileHelper,
        );
    }

    private static readAllBytes(fd: File): Uint8Array {
        const stream = new FileInputStream(fd);
        try {
            return stream.readAllBytes();
        } finally {
            stream.close();
        }
    }

    /**
    Java's `importRGB(File)`: DDS files are read as compressed images, the
    raster formats of Java's AWT helper (JPEG, PNG and, as Java's own branch,
    binary PPM) through `ImagePersistenceRasterImport`, the other formats
    through the registered file helpers (`ImagePersistenceTarga` for `tga`),
    and an unknown format answers Java's test pattern. The extension is
    Java's, so its case matters. The native PNG reader is a JNI boundary with
    no TypeScript counterpart (see the Phase 33 record), so its fast path and
    its missing-library notice do not apply.
    */
    public static override importRGB(is: InputStream): RGBImageUncompressed;
    public static override importRGB<T extends Image = RGBImageUncompressed>(fd: File): T;
    public static override importRGB(source: InputStream | File): Image {
        if (!(source instanceof File)) {
            return ImagePersistenceBase.importRGB(source);
        }
        const inImageFd = source;
        const type = FilePersistenceElement.extractExtensionFromFile(inImageFd);

        if (type === "dds") {
            return ImagePersistence.recognized(ImagePersistenceDds.importImage(inImageFd), inImageFd);
        }

        if (ImagePersistence.RASTER_TYPES.includes(type)) {
            return ImagePersistenceRasterImport.importRGB(inImageFd.getPath().toString());
        }

        //-----------------------------------------------------------------
        const helpers = ImagePersistence.fileHelpers();
        let i: number;
        for (i = 0; i < helpers.length; i++) {
            if (helpers[i]!.rgbFormatSupported(type)) {
                return helpers[i]!.importRGBFromFile(inImageFd);
            }
        }

        return ImagePersistence.createNotAvailableImageRGB();
    }

    /** The formats Java reads through its AWT helper, plus Java's own `ppm` branch. */
    private static readonly RASTER_TYPES: readonly string[] = ["png", "jpg", "jpeg", "ppm"];

    /**
    Java's `importRGBA(File)`: the raster formats as in `importRGB`, the
    registered file helpers (`tga`), `dds` through `importDDSRGBA`, and an
    `ImageNotRecognizedException` for any other format.
    */
    public static override importRGBA(is: InputStream): RGBAImageUncompressed;
    public static override importRGBA(fd: File): RGBAImageUncompressed | null;
    public static override importRGBA(source: InputStream | File): RGBAImageUncompressed | null {
        if (!(source instanceof File)) {
            return ImagePersistenceBase.importRGBA(source);
        }
        const inImageFd = source;
        const type = FilePersistenceElement.extractExtensionFromFile(inImageFd);

        if (ImagePersistence.RASTER_TYPES.includes(type)) {
            return ImagePersistenceRasterImport.importRGBA(inImageFd.getPath().toString());
        }

        //-----------------------------------------------------------------
        const helpers = ImagePersistence.fileHelpers();
        let i: number;
        for (i = 0; i < helpers.length; i++) {
            if (helpers[i]!.rgbaFormatSupported(type)) {
                return helpers[i]!.importRGBAFromFile(inImageFd);
            }
        }

        if (type === "dds") {
            //delete retImage;
            return ImagePersistence.recognized(ImagePersistenceDds.importRGBA(inImageFd), inImageFd);
        }

        throw new ImageNotRecognizedException("Image not recognized", inImageFd.getPath().toString());
    }

    /**
    Java's `importIndexedColor(File)`: the registered file helpers, then the
    SGI `bw` branch of the platform-neutral class.
    */
    public static override importIndexedColor(
        fileContent: Uint8Array,
        sourceName: string,
    ): IndexedColorImageUncompressed;
    public static override importIndexedColor(fd: File): IndexedColorImageUncompressed;
    public static override importIndexedColor(
        source: Uint8Array | File,
        sourceName?: string,
    ): IndexedColorImageUncompressed {
        if (!(source instanceof File)) {
            return ImagePersistenceBase.importIndexedColor(source, sourceName!);
        }
        const inImageFd = source;
        const type = FilePersistenceElement.extractExtensionFromFile(inImageFd);

        const helpers = ImagePersistence.fileHelpers();
        let i: number;
        for (i = 0; i < helpers.length; i++) {
            if (helpers[i]!.indexedColorFormatSupported(type)) {
                return helpers[i]!.importIndexedColorFromFile(inImageFd);
            }
        }

        if (type === "bw") {
            let fileContent: Uint8Array;
            try {
                fileContent = ImagePersistence.readAllBytes(inImageFd);
            } catch (e) {
                // Java's readImageSGI(File) opens the file itself, reports the
                // failure and answers null, so importIndexedColor sees no image
                Logger.reportMessage(
                    null,
                    VSDK.ERROR,
                    "ImagePersistenceSGI.readImageSGI",
                    "Error reading image from " +
                        inImageFd.getAbsolutePath().toString() +
                        "\n" +
                        // Java's Throwable.toString carries the qualified class name
                        (e instanceof FileNotFoundException ? "java.io." : "") +
                        String(e),
                );
                throw new ImageNotRecognizedException("Convertion needed", inImageFd.getPath().toString());
            }
            return ImagePersistenceBase.importIndexedColor(fileContent, inImageFd.getAbsolutePath().toString());
        }
        throw new ImageNotRecognizedException("Image not recognized", inImageFd.getPath().toString());
    }

    /**
    This method writes the contents of the specified image to a file in
    binary JPEG image format. Returns true if everything
    works fine, false if something fails, like a permission access denied
    or if storage device runs out of space.
    */
    public static override exportJPG(os: OutputStream, img: Image): void;
    public static override exportJPG(fd: File, img: Image): boolean;
    public static override exportJPG(target: OutputStream | File, img: Image): boolean | void {
        if (!(target instanceof File)) {
            ImagePersistenceBase.exportJPG(target, img);
            return;
        }
        if (ImagePersistence.jpgHelper() === null) {
            ImagePersistence.reportMissingHelper("JPG");
            return false;
        }
        try {
            const fos = new FileOutputStream(target);
            try {
                ImagePersistenceBase.exportJPG(fos, img);
            } finally {
                fos.close();
            }
        } catch {
            return false;
        }
        return true;
    }

    public static exportGIF(fd: File, img: Image): boolean {
        const helpers = ImagePersistence.fileHelpers();
        let i: number;

        for (i = 0; i < helpers.length; i++) {
            if (helpers[i]!.gifExportSupported()) {
                return helpers[i]!.exportGIFToFile(fd, img);
            }
        }

        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, not saving GIF image",
        );
        return false;
    }

    /**
    This method writes the contents of the specified image to a file in
    binary RGB uncompressed BMP format, with its rows from the bottom one,
    each padded to a multiple of 4 bytes. Returns true if everything
    works fine, false if something fails, like a permission access denied
    or if storage device runs out of space.
    */
    public static exportBMP(fd: File, img: Image | null): boolean {
        if (img === null) {
            return false;
        }
        try {
            const writer = new BufferedOutputStream(new FileOutputStream(fd));
            try {
                const rowBytes = img.getXSize() * 3;
                const padding = (4 - (rowBytes % 4)) % 4;
                const dataSize = (rowBytes + padding) * img.getYSize();

                //- Write BMP header ------------------------------------------
                FilePersistenceElement.writeBytes(writer, Uint8Array.of(0x42, 0x4d));
                FilePersistenceElement.writeLongLE(writer, dataSize + 54);
                FilePersistenceElement.writeLongLE(writer, 0);
                FilePersistenceElement.writeLongLE(writer, 54);

                //- Write Windows V3 DIB header -------------------------------
                FilePersistenceElement.writeLongLE(writer, 40);
                FilePersistenceElement.writeLongLE(writer, img.getXSize());
                FilePersistenceElement.writeLongLE(writer, img.getYSize());
                FilePersistenceElement.writeSignedShortLE(writer, 1);
                FilePersistenceElement.writeSignedShortLE(writer, 24);
                FilePersistenceElement.writeLongLE(writer, 0);
                FilePersistenceElement.writeLongLE(writer, dataSize);
                FilePersistenceElement.writeLongLE(writer, 2835);
                FilePersistenceElement.writeLongLE(writer, 2835);
                FilePersistenceElement.writeLongLE(writer, 0);
                FilePersistenceElement.writeLongLE(writer, 0);

                //- Pixels, as blue, green and red bytes ----------------------
                const pixel = new RGBPixel();
                for (let y = img.getYSize() - 1; y >= 0; y--) {
                    for (let x = 0; x < img.getXSize(); x++) {
                        img.getPixelRgb(x, y, pixel);
                        writer.write(pixel.getB());
                        writer.write(pixel.getG());
                        writer.write(pixel.getR());
                    }
                    for (let i = 0; i < padding; i++) {
                        writer.write(0);
                    }
                }
            } finally {
                writer.close();
            }
        } catch {
            return false;
        }
        return true;
    }

    /**
    This method writes the contents of the specified image to a file in
    binary GrayScale PPM format (i.e. P5 PPM sub-format). Returns true if
    everything works fine, false if something fails, like a permission access
    denied or if storage device runs out of space.
    */
    public static exportPNM(fd: File, img: Image | null): boolean {
        if (img === null) {
            return false;
        }
        try {
            const writer = new BufferedOutputStream(new FileOutputStream(fd));
            try {
                const header =
                    "P5\n" +
                    "# Image generated by VitralSDK (https://github.com/OscarChavarro/vitral)\n" +
                    img.getXSize() +
                    " " +
                    img.getYSize() +
                    "\n" +
                    "255\n";
                const arr = new TextEncoder().encode(header);
                writer.writeBytes(arr, 0, arr.length);

                for (let y = 0; y < img.getYSize(); y++) {
                    for (let x = 0; x < img.getXSize(); x++) {
                        writer.write(img.getPixel8bitGrayScale(x, y));
                    }
                }
            } finally {
                writer.close();
            }
        } catch {
            return false;
        }
        return true;
    }

    public static override exportPNG(os: OutputStream, img: Image): void;
    public static override exportPNG(fd: File, img: Image): void;
    public static override exportPNG(target: OutputStream | File, img: Image): void {
        if (!(target instanceof File)) {
            ImagePersistenceBase.exportPNG(target, img);
            return;
        }
        try {
            const fos = new FileOutputStream(target);
            const writer = new BufferedOutputStream(fos);
            ImagePersistenceBase.exportPNG(writer, img);
            writer.flush();
            writer.close();
            fos.close();
        } catch {
            Logger.reportMessage(null, VSDK.WARNING, "ImagePersistence", "Error saving PNG image");
        }
    }

    /**
    This method writes the contents of the specified image to a file in
    PNG format with 8 bits per pixel and a palette (color type 3): the
    indexes of the image and the first 256 colors of its color table.
    Indexes beyond the palette take its last color, as in getPixelRgb.
    No helper is needed.
    @param fd
    @param img
    @return true if export was successful, false otherwise (also for an
    image without pixels or without colors)
    */
    public static override exportPNG_8bitIndexed(os: OutputStream, img: IndexedColorImageUncompressed | null): boolean;
    public static override exportPNG_8bitIndexed(fd: File, img: IndexedColorImageUncompressed | null): boolean;
    public static override exportPNG_8bitIndexed(
        target: OutputStream | File,
        img: IndexedColorImageUncompressed | null,
    ): boolean {
        if (!(target instanceof File)) {
            return ImagePersistenceBase.exportPNG_8bitIndexed(target, img);
        }
        if (img === null) {
            return false;
        }
        try {
            const fos = new FileOutputStream(target);
            const writer = new BufferedOutputStream(fos);
            const result = ImagePersistenceBase.exportPNG_8bitIndexed(writer, img);
            writer.close();
            fos.close();
            return result;
        } catch {
            return false;
        }
    }

    /**
    This method writes the contents of the specified image to a file in
    binary RGB PPM format (i.e. P6 PPM sub-format). Returns true if everything
    works fine, false if something fails, like a permission access denied
    or if storage device runs out of space.
    @param fd
    @param img
    @return
    */
    public static override exportPPM(os: OutputStream, img: Image): boolean;
    public static override exportPPM(fd: File, img: Image): boolean;
    public static override exportPPM(target: OutputStream | File, img: Image): boolean {
        if (!(target instanceof File)) {
            return ImagePersistenceBase.exportPPM(target, img);
        }
        try {
            const fos = new FileOutputStream(target);
            const writer = new BufferedOutputStream(fos);
            const result = ImagePersistenceBase.exportPPM(writer, img);
            writer.flush();
            writer.close();
            fos.close();
            return result;
        } catch {
            return false;
        }
    }

    /**
    This method writes the contents of the specified high dynamic range image
    to a file in the RGBE format of the Radiance system (.pic or .hdr files),
    keeping the unbounded range of its components (see ImagePersistenceRgbe).
    @param fd
    @param img
    @return true if export was successful, false otherwise
    */
    public static override exportRGBE(os: OutputStream, img: RGBImageFloatUncompressed | null): boolean;
    public static override exportRGBE(fd: File, img: RGBImageFloatUncompressed | null): boolean;
    public static override exportRGBE(target: OutputStream | File, img: RGBImageFloatUncompressed | null): boolean {
        if (!(target instanceof File)) {
            return ImagePersistenceBase.exportRGBE(target, img);
        }
        if (img === null) {
            return false;
        }
        try {
            const fos = new FileOutputStream(target);
            const writer = new BufferedOutputStream(fos);
            const status = ImagePersistenceBase.exportRGBE(writer, img);
            writer.flush();
            writer.close();
            fos.close();
            return status;
        } catch {
            return false;
        }
    }

    /**
    Loads a high dynamic range image from a file in the RGBE format of the
    Radiance system (.pic or .hdr files).
    @param inImageFd - The file containing the image
    @return the image, or null if the file could not be read as an RGBE image
    */
    public static importRGBE(inImageFd: File): RGBImageFloatUncompressed | null {
        const rgbeImportName = inImageFd.getPath().toString();
        if (!inImageFd.exists()) {
            Logger.reportMessage(null, VSDK.ERROR, "importRGBE", "Cannot open RGBE file " + rgbeImportName);
            return null;
        }
        let image: RGBImageFloatUncompressed | null = null;
        let reader: BufferedInputStream | null = null;
        try {
            reader = new BufferedInputStream(new FileInputStream(inImageFd));
            image = ImagePersistenceRgbe.importRgbe(reader);
        } catch {
            image = null;
        } finally {
            if (reader !== null) {
                reader.close();
            }
        }
        if (image === null) {
            Logger.reportMessage(null, VSDK.ERROR, "importRGBE", "Not a readable RGBE image: " + rgbeImportName);
        }
        return image;
    }
}
