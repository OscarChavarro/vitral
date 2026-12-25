import { BufferedInputStream } from "@vitral/base/java/io/BufferedInputStream";
import { DataInputStream } from "@vitral/base/java/io/DataInputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import { ImageNotRecognizedException } from "@vitral/base/vsdk/toolkit/io/image/ImageNotRecognizedException";
import { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageUncompressed";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import type { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { ImagePersistenceFileHelper } from "./ImagePersistenceFileHelper.js";

/**
The ImagePersistenceTarga class reads targa images (the image files with .tga
extension) of true color, with 24 or 32 bits by pixel, uncompressed or run
length encoded. Their rows are stored from the bottom of the image, unless
the image descriptor tells that they start at its top. The images with color
maps (in their true color images, the map is skipped) and the gray scale
ones are not supported.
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
        const dis = new DataInputStream(new BufferedInputStream(new FileInputStream(srcFile), 8192));
        try {
            this.idLength = dis.readUnsignedByte();
            this.colorMapType = dis.readUnsignedByte();
            this.imageType = dis.readUnsignedByte();
            this.cMapStart = ImagePersistenceTarga.readShortLE(dis);
            this.cMapLength = ImagePersistenceTarga.readShortLE(dis);
            this.cMapDepth = dis.readUnsignedByte();
            this.xOffset = ImagePersistenceTarga.readShortLE(dis);
            this.yOffset = ImagePersistenceTarga.readShortLE(dis);
            this.xSize = ImagePersistenceTarga.readShortLE(dis);
            this.ySize = ImagePersistenceTarga.readShortLE(dis);
            this.pixelDepth = dis.readUnsignedByte();
            this.imageDescriptor = dis.readUnsignedByte();

            switch (this.imageType) {
                case ImagePersistenceTarga.TYPE_TRUE_COLOR:
                case ImagePersistenceTarga.TYPE_RLE_TRUE_COLOR:
                    break;
                case ImagePersistenceTarga.TYPE_COLOR_MAPPED:
                case ImagePersistenceTarga.TYPE_RLE_COLOR_MAPPED:
                    throw new ImageNotRecognizedException("Cannot load images with color map", name);
                case ImagePersistenceTarga.TYPE_GRAY_SCALE:
                case ImagePersistenceTarga.TYPE_RLE_GRAY_SCALE:
                    throw new ImageNotRecognizedException("Cannot load gray scale images", name);
                default:
                    throw new ImageNotRecognizedException("Image type not recognized: " + this.imageType, name);
            }
            if (this.pixelDepth !== 24 && this.pixelDepth !== 32) {
                throw new ImageNotRecognizedException(
                    "Cannot load images of " + this.pixelDepth + " bits by pixel",
                    name,
                );
            }

            // The identification text and the color map are skipped
            const colorMapBytes = this.colorMapType === 0 ? 0 : this.cMapLength * Math.trunc((this.cMapDepth + 7) / 8);
            dis.readFully(new Uint8Array(this.idLength + colorMapBytes));

            this.pixels = new Int8Array(this.xSize * this.ySize * this.bytesPerPixel());
            if (this.imageType === ImagePersistenceTarga.TYPE_TRUE_COLOR) {
                this.readUncompressed(dis, this.pixels);
            } else {
                this.readRunLength(dis, this.pixels);
            }
        } finally {
            dis.close();
        }
    }

    private static readShortLE(dis: DataInputStream): number {
        const low = dis.readUnsignedByte();
        return low | (dis.readUnsignedByte() << 8);
    }

    private bytesPerPixel(): number {
        return this.pixelDepth / 8;
    }

    /**
    Reads a pixel, stored as blue, green, red (and alpha) bytes, as red,
    green, blue (and alpha).
    */
    private static readPixel(dis: DataInputStream, pixel: Int8Array): void {
        dis.readFully(new Uint8Array(pixel.buffer));
        const blue = pixel[0]!;
        pixel[0] = pixel[2]!;
        pixel[2] = blue;
    }

    private readUncompressed(dis: DataInputStream, pixels: Int8Array): void {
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
    private readRunLength(dis: DataInputStream, pixels: Int8Array): void {
        const pixel = new Int8Array(this.bytesPerPixel());
        const count = this.xSize * this.ySize;
        let p = 0;
        while (p < count) {
            const header = dis.readUnsignedByte();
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
    private openOrReport(inFileFd: File): Int8Array {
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
        return this.pixels!;
    }

    public override importRGBFromFile(inFileFd: File): RGBImageUncompressed {
        const pixels = this.openOrReport(inFileFd);

        const img = new RGBImageUncompressed();
        img.init(this.xSize, this.ySize);
        let i = 0;
        for (let row = 0; row < this.ySize; row++) {
            for (let x = 0; x < this.xSize; x++) {
                img.putPixel(x, this.imageRow(row), pixels[i]! & 0xff, pixels[i + 1]! & 0xff, pixels[i + 2]! & 0xff);
                i += this.bytesPerPixel();
            }
        }
        return img;
    }

    /** The images of 24 bits by pixel are opaque. */
    public override importRGBAFromFile(inFileFd: File): RGBAImageUncompressed {
        const pixels = this.openOrReport(inFileFd);

        const img = new RGBAImageUncompressed();
        img.init(this.xSize, this.ySize);
        let i = 0;
        for (let row = 0; row < this.ySize; row++) {
            for (let x = 0; x < this.xSize; x++) {
                const alpha = this.pixelDepth === 32 ? pixels[i + 3]! & 0xff : 255;
                img.putPixel(
                    x,
                    this.imageRow(row),
                    pixels[i]! & 0xff,
                    pixels[i + 1]! & 0xff,
                    pixels[i + 2]! & 0xff,
                    alpha,
                );
                i += this.bytesPerPixel();
            }
        }
        return img;
    }

    public getPixels(): Int8Array | null {
        return this.pixels;
    }
}
