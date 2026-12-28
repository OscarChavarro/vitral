import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import type { Image } from "@vitral/base/vsdk/toolkit/media/image/Image";
import { ImageOperations } from "@vitral/base/vsdk/toolkit/media/image/ImageOperations";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import { ImageNotRecognizedException } from "@vitral/base/vsdk/toolkit/io/image/ImageNotRecognizedException";
import { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageUncompressed";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import type { File } from "../../../../java/io/File.js";

import { ImagePersistenceFileHelper } from "./ImagePersistenceFileHelper.js";

/**
The ImagePersistenceTarga class reads targa images (the image files with .tga
extension) of gray levels with 8 or 16 bits, or true color with 24 or 32 bits by pixel, uncompressed or run
length encoded. Their rows are stored from the bottom of the image, unless
the image descriptor tells that they start at its top. The images with color
maps (in their true color images, the map is skipped) are not supported.
*/
export class ImagePersistenceTarga extends ImagePersistenceFileHelper {
    private static readonly TYPE_COLOR_MAPPED = 1;
    private static readonly TYPE_TRUE_COLOR = 2;
    private static readonly TYPE_GRAY_SCALE = 3;
    private static readonly TYPE_RLE_COLOR_MAPPED = 9;
    private static readonly TYPE_RLE_TRUE_COLOR = 10;
    private static readonly TYPE_RLE_GRAY_SCALE = 11;
    /** Bit of the image descriptor set when the first row is the top one */
    private static readonly TOP_ORIGIN = 0x20;
    /** Bit of a run length packet header set when its pixel is repeated */
    private static readonly REPEATED_PACKET = 0x80;

    private idLength = 0;
    private colorMapType = 0;
    private imageType = 0;
    private cMapStart = 0;
    private cMapLength = 0;
    private cMapDepth = 0;
    private xOffset = 0;
    private yOffset = 0;
    private xSize = 0;
    private ySize = 0;
    private pixelDepth = 0;
    private imageDescriptor = 0;
    /** The pixels as red, green, blue (and alpha) bytes, in the order of the file */
    private pixels: Int8Array | null = null;

    public constructor() {
        super();
    }

    public override rgbFormatSupported(fileExtension: string): boolean {
        return fileExtension === "tga";
    }

    public override rgbaFormatSupported(fileExtension: string): boolean {
        return fileExtension === "tga";
    }

    private open(srcFile: File): void {
        const name = srcFile.getPath().toString();
        const dis = FilePersistenceElement.open(srcFile);
        try {
            this.read(dis, name);
        } finally {
            dis.close();
        }
    }

    private read(dis: PersistenceElement, name: string): void {
        this.idLength = dis.readUInt8();
        this.colorMapType = dis.readUInt8();
        this.imageType = dis.readUInt8();
        this.cMapStart = dis.readUInt16LE();
        this.cMapLength = dis.readUInt16LE();
        this.cMapDepth = dis.readUInt8();
        this.xOffset = dis.readUInt16LE();
        this.yOffset = dis.readUInt16LE();
        this.xSize = dis.readUInt16LE();
        this.ySize = dis.readUInt16LE();
        this.pixelDepth = dis.readUInt8();
        this.imageDescriptor = dis.readUInt8();

        switch (this.imageType) {
            case ImagePersistenceTarga.TYPE_TRUE_COLOR:
            case ImagePersistenceTarga.TYPE_RLE_TRUE_COLOR:
                break;
            case ImagePersistenceTarga.TYPE_COLOR_MAPPED:
            case ImagePersistenceTarga.TYPE_RLE_COLOR_MAPPED:
                throw new ImageNotRecognizedException("Cannot load images with color map", name);
            case ImagePersistenceTarga.TYPE_GRAY_SCALE:
            case ImagePersistenceTarga.TYPE_RLE_GRAY_SCALE:
                break;
            default:
                throw new ImageNotRecognizedException("Image type not recognized: " + this.imageType, name);
        }
        const gray =
            this.imageType === ImagePersistenceTarga.TYPE_GRAY_SCALE ||
            this.imageType === ImagePersistenceTarga.TYPE_RLE_GRAY_SCALE;
        if (gray ? this.pixelDepth !== 8 && this.pixelDepth !== 16 : this.pixelDepth !== 24 && this.pixelDepth !== 32) {
            throw new ImageNotRecognizedException("Cannot load images of " + this.pixelDepth + " bits by pixel", name);
        }

        // The identification text and the color map are skipped
        const colorMapBytes = this.colorMapType === 0 ? 0 : this.cMapLength * Math.trunc((this.cMapDepth + 7) / 8);
        const skip = this.idLength + colorMapBytes;
        dis.readBytes(new Uint8Array(skip), 0, skip);
        if (this.xSize * this.ySize * this.bytesPerPixel() > 0x7fffffff)
            throw new ImageNotRecognizedException("Image too large", name);

        this.pixels = new Int8Array(this.xSize * this.ySize * this.bytesPerPixel());
        if (
            this.imageType === ImagePersistenceTarga.TYPE_TRUE_COLOR ||
            this.imageType === ImagePersistenceTarga.TYPE_GRAY_SCALE
        ) {
            this.readUncompressed(dis, this.pixels);
        } else {
            this.readRunLength(dis, this.pixels);
        }
    }

    private bytesPerPixel(): number {
        return this.pixelDepth / 8;
    }

    /**
    Reads a pixel, stored as blue, green, red (and alpha) bytes, as red,
    green, blue (and alpha).
    */
    private static readPixel(dis: PersistenceElement, pixel: Int8Array): void {
        dis.readBytes(new Uint8Array(pixel.buffer), 0, pixel.length);
        if (pixel.length < 3) return;
        const blue = pixel[0]!;
        pixel[0] = pixel[2]!;
        pixel[2] = blue;
    }

    private readUncompressed(dis: PersistenceElement, pixels: Int8Array): void {
        const pixel = new Int8Array(this.bytesPerPixel());
        for (let p = 0; p < this.xSize * this.ySize; p++) {
            ImagePersistenceTarga.readPixel(dis, pixel);
            pixels.set(pixel, p * pixel.length);
        }
    }

    /**
    Reads packets of up to 128 pixels, given by a header byte with the count
    minus one, followed by a pixel that is repeated or by its pixels.
    */
    private readRunLength(dis: PersistenceElement, pixels: Int8Array): void {
        const pixel = new Int8Array(this.bytesPerPixel());
        const count = this.xSize * this.ySize;
        let p = 0;
        while (p < count) {
            const header = dis.readUInt8();
            const length = (header & ~ImagePersistenceTarga.REPEATED_PACKET) + 1;
            const repeated = (header & ImagePersistenceTarga.REPEATED_PACKET) !== 0;
            if (repeated) {
                ImagePersistenceTarga.readPixel(dis, pixel);
            }
            for (let i = 0; i < length && p < count; i++, p++) {
                if (!repeated) {
                    ImagePersistenceTarga.readPixel(dis, pixel);
                }
                pixels.set(pixel, p * pixel.length);
            }
        }
    }

    /** @return the row of the image with the row of the file */
    private imageRow(fileRow: number): number {
        if ((this.imageDescriptor & ImagePersistenceTarga.TOP_ORIGIN) !== 0) {
            return fileRow;
        }
        return this.ySize - 1 - fileRow;
    }

    /**
    This method returns the pixel depth, which can be 24 (a red green and blue
    component per pixel each consisting of 8 bits) or 32 (a red green, blue
    and alpha component per pixel each consisting of 8 bits).

    @return the pixel depth of this targa image
    */
    public getPixelDepth(): number {
        return this.pixelDepth;
    }

    public printInfo(): void {
        console.log("idLength: " + this.idLength);
        console.log("colorMapType: " + this.colorMapType);
        console.log("imageType: " + this.imageType);
        console.log("cMapStart: " + this.cMapStart);
        console.log("cMapLength: " + this.cMapLength);
        console.log("cMapDepth: " + this.cMapDepth);
        console.log("xOffset: " + this.xOffset);
        console.log("yOffset: " + this.yOffset);
        console.log("xSize: " + this.xSize);
        console.log("ySize: " + this.ySize);
        console.log("pixelDepth: " + this.pixelDepth);
        console.log("imageDescriptor: " + this.imageDescriptor);
    }

    /**
    Returns the ySize in pixels of this targa image
    @return The ySize of this tagra image
    */
    public getYSize(): number {
        return this.ySize;
    }

    /**
    Returns the xSize in pixels of this targa image
    @return The xSize of this tagra image
    */
    public getXSize(): number {
        return this.xSize;
    }

    /**
    This method returns an array of bytes that represents the raw pixel data of
    this image. If the image's ySize is 32, the xSize is 64 and the depth
    value is 32, it returns an array of 32*64*4 bytes, because it has 32*64
    pixels and 32 bits (4 bytes) of data per pixel.

    @return The pixel data for this targa image
    */
    public getTexture(): Int8Array | null {
        return this.pixels;
    }

    /** Java's `open`, with `IOException` reported as an unrecognized image. */
    private openOrReport(inFileFd: File): void {
        try {
            this.open(inFileFd);
        } catch (ioe) {
            if (ioe instanceof IOException) {
                throw new ImageNotRecognizedException(
                    "I/O Error while reading the image",
                    inFileFd.getPath().toString(),
                );
            }
            throw ioe;
        }
    }

    /** Java's `readOrReport`: a cut image is an unrecognized one too. */
    private readOrReport(elementRef: PersistenceElement, name: string): void {
        try {
            this.read(elementRef, name);
        } catch (ioe) {
            if (ioe instanceof IOException) {
                throw new ImageNotRecognizedException("I/O Error while reading the image: " + name, null);
            }
            throw ioe;
        }
    }

    /** The rows of the file, in the order of the memory of the image, which has the same pixels */
    private copyRows(imageRef: Image): void {
        const rowSize = this.xSize * this.bytesPerPixel();
        const target = imageRef.getRawImageDirectBuffer();
        if (target === null || rowSize === 0) {
            return;
        }
        const pixels = this.pixels!;
        const fromTop = (this.imageDescriptor & ImagePersistenceTarga.TOP_ORIGIN) !== 0;
        if (fromTop === imageRef.isRawImageFromTop()) {
            target.set(pixels);
            return;
        }
        for (let row = 0; row < this.ySize; row++) {
            target.set(pixels.subarray(row * rowSize, (row + 1) * rowSize), (this.ySize - 1 - row) * rowSize);
        }
    }

    private createImage(): Image {
        const img = ImageOperations.createImage(this.bytesPerPixel(), this.xSize, this.ySize)!;
        this.copyRows(img);
        return img;
    }

    private createRGB(): RGBImageUncompressed {
        const img = new RGBImageUncompressed();
        img.init(this.xSize, this.ySize);
        const length = this.bytesPerPixel();
        if (length === 3) {
            this.copyRows(img);
            return img;
        }
        const pixels = this.pixels!;
        const green = length < 3 ? 0 : 1;
        const blue = length < 3 ? 0 : 2;
        let i = 0;
        for (let row = 0; row < this.ySize; row++) {
            for (let x = 0; x < this.xSize; x++) {
                img.putPixel(
                    x,
                    this.imageRow(row),
                    pixels[i]! & 0xff,
                    pixels[i + green]! & 0xff,
                    pixels[i + blue]! & 0xff,
                );
                i += length;
            }
        }
        return img;
    }

    private createRGBA(): RGBAImageUncompressed {
        const img = new RGBAImageUncompressed();
        img.init(this.xSize, this.ySize);
        const length = this.bytesPerPixel();
        if (length === 4) {
            this.copyRows(img);
            return img;
        }
        const pixels = this.pixels!;
        const green = length < 3 ? 0 : 1;
        const blue = length < 3 ? 0 : 2;
        let i = 0;
        for (let row = 0; row < this.ySize; row++) {
            for (let x = 0; x < this.xSize; x++) {
                const alpha = length === 2 ? pixels[i + 1]! & 0xff : 255;
                img.putPixel(
                    x,
                    this.imageRow(row),
                    pixels[i]! & 0xff,
                    pixels[i + green]! & 0xff,
                    pixels[i + blue]! & 0xff,
                    alpha,
                );
                i += length;
            }
        }
        return img;
    }

    /** The gray level of the images of gray scale is repeated in the three components. */
    public override importRGBFromFile(inFileFd: File): RGBImageUncompressed {
        this.openOrReport(inFileFd);
        return this.createRGB();
    }

    public override importRGB(is: InputStream): RGBImageUncompressed;
    /** @param name of the image, for the messages */
    public override importRGB(elementRef: PersistenceElement, name: string): RGBImageUncompressed;
    public override importRGB(source: InputStream | PersistenceElement, name?: string): RGBImageUncompressed {
        if (name === undefined) {
            return super.importRGB(source as InputStream);
        }
        this.readOrReport(source as PersistenceElement, name);
        return this.createRGB();
    }

    /** The images of 8 and 24 bits by pixel are opaque. */
    public override importRGBAFromFile(inFileFd: File): RGBAImageUncompressed {
        this.openOrReport(inFileFd);
        return this.createRGBA();
    }

    public override importRGBA(is: InputStream): RGBAImageUncompressed;
    /** @param name of the image, for the messages */
    public override importRGBA(elementRef: PersistenceElement, name: string): RGBAImageUncompressed;
    public override importRGBA(source: InputStream | PersistenceElement, name?: string): RGBAImageUncompressed {
        if (name === undefined) {
            return super.importRGBA(source as InputStream);
        }
        this.readOrReport(source as PersistenceElement, name);
        return this.createRGBA();
    }

    /**
    The image with the components that the file has, without conversions.
    @param name of the image, for the messages
    @return an `IndexedColorImageUncompressed` of gray levels (8 bits), a
    `GrayAlphaImageUncompressed` (16), a `RGBImageUncompressed` (24) or a
    `RGBAImageUncompressed` (32)
    */
    public importImage(inFileFd: File): Image;
    public importImage(elementRef: PersistenceElement, name: string): Image;
    public importImage(source: File | PersistenceElement, name?: string): Image {
        if (name === undefined) this.openOrReport(source as File);
        else this.readOrReport(source as PersistenceElement, name);
        return this.createImage();
    }

    public getPixels(): Int8Array | null {
        return this.pixels;
    }
}
