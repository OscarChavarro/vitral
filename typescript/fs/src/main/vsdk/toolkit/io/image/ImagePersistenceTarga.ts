import { BufferedInputStream } from "@vitral/base/java/io/BufferedInputStream";
import { DataInputStream } from "@vitral/base/java/io/DataInputStream";
import { ArrayIndexOutOfBoundsException } from "@vitral/base/java/lang/ArrayIndexOutOfBoundsException";
import { NullPointerException } from "@vitral/base/java/lang/NullPointerException";
import { NegativeArraySizeException } from "@vitral/base/java/lang/NegativeArraySizeException";
import { IOException } from "@vitral/base/java/io/IOException";
import { ImageNotRecognizedException } from "@vitral/base/vsdk/toolkit/io/image/ImageNotRecognizedException";
import { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/RGBAImageUncompressed";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/RGBImageUncompressed";
import type { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { ImagePersistenceFileHelper } from "./ImagePersistenceFileHelper.js";

/**
The ImagePersistenceTarga class represents a targa image (the image files with .tga
extension)
*/
export class ImagePersistenceTarga extends ImagePersistenceFileHelper {
    private static readonly NO_TRANSPARENCY = 255;
    private static readonly FULL_TRANSPARENCY = 0;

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
    //private DirectColorModel cm;
    public pixels: Int8Array | null = null;

    public constructor() {
        super();
        void ImagePersistenceTarga.NO_TRANSPARENCY;
    }

    public override rgbFormatSupported(fileExtension: string): boolean {
        return fileExtension === "tga";
    }

    public override rgbaFormatSupported(fileExtension: string): boolean {
        return fileExtension === "tga";
    }

    /** The `pixels` array, which Java dereferences even when it was not allocated. */
    private static checkPixels(pixels: Int8Array | null): Int8Array {
        if (pixels === null) {
            // Java dereferences the null array
            throw new NullPointerException('Cannot store to byte/boolean array because "this.pixels" is null');
        }
        return pixels;
    }

    private open(srcFile: File): void {
        let red: number;
        let green: number;
        let blue: number;
        let alpha: number = ImagePersistenceTarga.FULL_TRANSPARENCY;
        let srcLine: number;

        let fis: FileInputStream;
        fis = new FileInputStream(srcFile);
        const bis = new BufferedInputStream(fis, 8192);
        const dis = new DataInputStream(bis);
        const name = srcFile.getPath().toCString();

        this.idLength = (dis.read() << 16) >> 16;
        this.colorMapType = (dis.read() << 16) >> 16;
        this.imageType = (dis.read() << 16) >> 16;
        this.cMapStart = this.flipEndian(dis.readShort());
        this.cMapLength = this.flipEndian(dis.readShort());
        this.cMapDepth = (dis.read() << 16) >> 16;
        this.xOffset = this.flipEndian(dis.readShort());
        this.yOffset = this.flipEndian(dis.readShort());
        this.xSize = this.flipEndian(dis.readShort());
        this.ySize = this.flipEndian(dis.readShort());
        this.pixelDepth = (dis.read() << 16) >> 16;

        if (this.pixelDepth === 24) {
            this.pixels = ImagePersistenceTarga.newByteArray(Math.imul(Math.imul(this.xSize, this.ySize), 3));
        } else {
            if (this.pixelDepth === 32) {
                this.pixels = ImagePersistenceTarga.newByteArray(Math.imul(Math.imul(this.xSize, this.ySize), 4));
            } else {
                console.error("ImagePersistenceTarga - cannot read file!");
            }
        }

        this.imageDescriptor = (dis.read() << 16) >> 16;

        if (this.idLength > 0) {
            bis.skip(this.idLength);
        }

        //printInfo();

        switch (this.imageType) {
            case 1:
                throw new ImageNotRecognizedException("Cannot load color indexed uncompressed images", name);
            case 2: {
                //descomprimidas, true type
                for (let i = 0; i < this.ySize - 1; i++) {
                    srcLine = Math.imul(i, this.xSize);
                    for (let j = 0; j < this.xSize; j++) {
                        blue = dis.readByte();
                        green = dis.readByte();
                        red = dis.readByte();
                        const pixels = ImagePersistenceTarga.checkPixels(this.pixels);
                        if (this.pixelDepth === 32) {
                            alpha = dis.readByte();
                            pixels[srcLine * 4 + 4 * j + 0] = red;
                            pixels[srcLine * 4 + 4 * j + 1] = green;
                            pixels[srcLine * 4 + 4 * j + 2] = blue;
                            pixels[srcLine * 4 + 4 * j + 3] = alpha;
                        } else {
                            pixels[srcLine * 3 + 3 * j + 0] = red;
                            pixels[srcLine * 3 + 3 * j + 1] = green;
                            pixels[srcLine * 3 + 3 * j + 2] = blue;
                        }
                    }
                }
                break;
            }
            case 3:
                throw new ImageNotRecognizedException("Cannot load uncompressed images in black and white", name);
            case 9:
                throw new ImageNotRecognizedException(
                    "Por el momento no se puede cargar imagenes comprimidas que usan color map",
                    name,
                );
            case 10: {
                console.log("Imagen comprimida usando true color");
                let pixel = 0;
                let pixIndex = 0;
                const tam = Math.imul(this.ySize, this.xSize);

                const trunc = 0x7f;
                let repetitionCount: number;
                while (pixel < tam) {
                    repetitionCount = dis.readByte();
                    if (repetitionCount <= 0) {
                        // RLE PACKET
                        repetitionCount = ((repetitionCount & trunc) << 24) >> 24;
                        blue = dis.readByte();
                        green = dis.readByte();
                        red = dis.readByte();

                        if (this.pixelDepth === 32) {
                            alpha = dis.readByte();
                        }
                        for (let i = 0; i <= repetitionCount; i++) {
                            const pixels = ImagePersistenceTarga.checkPixels(this.pixels);
                            ImagePersistenceTarga.store(pixels, pixIndex, red);
                            pixIndex++;
                            ImagePersistenceTarga.store(pixels, pixIndex, green);
                            pixIndex++;
                            ImagePersistenceTarga.store(pixels, pixIndex, blue);
                            pixIndex++;
                            if (this.pixelDepth === 32) {
                                ImagePersistenceTarga.store(pixels, pixIndex, alpha);
                                pixIndex++;
                            }

                            pixel++;

                            if (pixel === tam) {
                                break;
                            }
                        }
                    } else {
                        //RAW PACKET
                        for (let i = 0; i <= repetitionCount; i++) {
                            blue = dis.readByte();
                            green = dis.readByte();
                            red = dis.readByte();
                            if (this.pixelDepth === 32) {
                                alpha = dis.readByte();
                            }
                            const pixels = ImagePersistenceTarga.checkPixels(this.pixels);
                            ImagePersistenceTarga.store(pixels, pixIndex, red);
                            pixIndex++;
                            ImagePersistenceTarga.store(pixels, pixIndex, green);
                            pixIndex++;
                            ImagePersistenceTarga.store(pixels, pixIndex, blue);
                            pixIndex++;
                            if (this.pixelDepth === 32) {
                                ImagePersistenceTarga.store(pixels, pixIndex, alpha);
                                pixIndex++;
                            }
                            pixel++;
                            if (pixel === tam) {
                                break;
                            }
                        }
                    }
                }
                break;
            }
            case 11:
                throw new ImageNotRecognizedException(
                    "Por el momento no se puede cargar imagenes comprimidas en blanco y negro",
                    name,
                );
            default:
                throw new ImageNotRecognizedException("No se reconoce el tipo de imagen en el archivo.", name);
        }
        fis.close();
    }

    /** `new byte[n]`, with Java's exception for a negative size. */
    private static newByteArray(n: number): Int8Array {
        if (n < 0) throw new NegativeArraySizeException(String(n));
        return new Int8Array(n);
    }

    /** A Java array store, with its bounds check. */
    private static store(pixels: Int8Array, index: number, value: number): void {
        if (index >= pixels.length) {
            throw new ArrayIndexOutOfBoundsException("Index " + index + " out of bounds for length " + pixels.length);
        }
        pixels[index] = value;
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

    private flipEndian(signedShort: number): number {
        const input = signedShort & 0xffff;
        return (((input << 8) | ((input & 0xff00) >>> 8)) << 16) >> 16;
    }

    /** Java's `open`, with `IOException` reported as an unrecognized image. */
    private openOrReport(inFileFd: File): void {
        try {
            this.open(inFileFd);
        } catch (ioe) {
            if (ioe instanceof IOException) {
                throw new ImageNotRecognizedException(
                    "I/O Error while reading the image",
                    inFileFd.getPath().toCString(),
                );
            }
            throw ioe;
        }
    }

    public override importRGBFromFile(inFileFd: File): RGBImageUncompressed {
        let img: RGBImageUncompressed;
        this.openOrReport(inFileFd);

        let x: number;
        let y: number;
        let r: number;
        let g: number;
        let b: number;
        let i = 0;

        img = new RGBImageUncompressed();
        img.init(this.xSize, this.ySize);

        for (y = 0; y < this.ySize; y++) {
            for (x = 0; x < this.xSize; x++) {
                if (this.pixelDepth === 32) {
                    const pixels = this.pixels!;
                    r = pixels[i]!;
                    i++;
                    g = pixels[i]!;
                    i++;
                    b = pixels[i]!;
                    i++;
                    i++;
                } else if (this.pixelDepth === 24) {
                    const pixels = this.pixels!;
                    r = pixels[i]!;
                    i++;
                    g = pixels[i]!;
                    i++;
                    b = pixels[i]!;
                    i++;
                } else {
                    r = g = b = 0;
                }
                img.putPixel(x, this.ySize - 1 - y, r & 0xff, g & 0xff, b & 0xff);
            }
        }
        return img;
    }

    public override importRGBAFromFile(inFileFd: File): RGBAImageUncompressed {
        let img: RGBAImageUncompressed;
        let x: number;
        let y: number;
        let r: number;
        let g: number;
        let b: number;
        let a: number;
        let i = 0;

        this.openOrReport(inFileFd);

        img = new RGBAImageUncompressed();
        img.init(this.xSize, this.ySize);

        for (y = 0; y < this.ySize; y++) {
            for (x = 0; x < this.xSize; x++) {
                if (this.pixelDepth === 32) {
                    const pixels = this.pixels!;
                    r = pixels[i]!;
                    i++;
                    g = pixels[i]!;
                    i++;
                    b = pixels[i]!;
                    i++;
                    a = pixels[i]!;
                    i++;
                } else if (this.pixelDepth === 24) {
                    const pixels = this.pixels!;
                    r = pixels[i]!;
                    i++;
                    g = pixels[i]!;
                    i++;
                    b = pixels[i]!;
                    i++;
                    a = -1;
                } else {
                    r = g = b = 0;
                    a = -1;
                }
                img.putPixel(x, this.ySize - 1 - y, r & 0xff, g & 0xff, b & 0xff, a & 0xff);
            }
        }
        return img;
    }
}
