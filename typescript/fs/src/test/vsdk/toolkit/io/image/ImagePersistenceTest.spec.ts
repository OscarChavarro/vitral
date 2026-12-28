import * as fs from "node:fs";
import * as os from "node:os";
import * as path from "node:path";
import { afterEach, beforeEach, describe, expect, it } from "vitest";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { ImageNotRecognizedException } from "@vitral/base/vsdk/toolkit/io/image/ImageNotRecognizedException";
import { IndexedColorImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/IndexedColorImageUncompressed";
import { RGBAImageCompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageCompressed";
import { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageUncompressed";
import { RGBAPixel } from "@vitral/base/vsdk/toolkit/media/image/RGBAPixel";
import { RGBColorPalette } from "@vitral/base/vsdk/toolkit/media/palette/RGBColorPalette";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import { RGBPixel } from "@vitral/base/vsdk/toolkit/media/image/RGBPixel";
import { File } from "../../../../../main/java/io/File.js";
import { ImagePersistence } from "../../../../../main/vsdk/toolkit/io/image/ImagePersistence.js";
import { ImagePersistenceTarga } from "../../../../../main/vsdk/toolkit/io/image/ImagePersistenceTarga.js";

// Images read from PPM, Targa and DDS files, and written as BMP and PNM files,
// through the image persistence front end.

function concatenated(first: Uint8Array, second: Uint8Array): Uint8Array {
    const out = new Uint8Array(first.length + second.length);
    out.set(first, 0);
    out.set(second, first.length);
    return out;
}

function ascii(text: string): Uint8Array {
    return new TextEncoder().encode(text);
}

function int32LE(data: Uint8Array, offset: number): number {
    return data[offset]! | (data[offset + 1]! << 8) | (data[offset + 2]! << 16) | (data[offset + 3]! << 24);
}

function rgb(image: RGBImageUncompressed, x: number, y: number): string {
    const p = new RGBPixel();
    image.getPixelRgb(x, y, p);
    return (p.getR() & 0xff) + " " + (p.getG() & 0xff) + " " + (p.getB() & 0xff);
}

function rgba(image: RGBAImageUncompressed, x: number, y: number): string {
    const p = new RGBAPixel();
    image.getPixelRgba(x, y, p);
    return (p.getR() & 0xff) + " " + (p.getG() & 0xff) + " " + (p.getB() & 0xff) + " " + (p.getA() & 0xff);
}

/** A targa header: no identification text unless given, no color map */
function targaHeader(
    idLength: number,
    colorMapType: number,
    type: number,
    colorMapLength: number,
    width: number,
    height: number,
    depth: number,
    descriptor: number,
): Uint8Array {
    return Uint8Array.of(
        idLength,
        colorMapType,
        type,
        0,
        0,
        colorMapLength & 0xff,
        colorMapLength >> 8,
        24,
        0,
        0,
        0,
        0,
        width & 0xff,
        width >> 8,
        height & 0xff,
        height >> 8,
        depth,
        descriptor,
    );
}

/** A DDS header of 4x4 pixels with DXT1 blocks */
function ddsHeader(): Uint8Array {
    const header = new Uint8Array(128);
    header.set(ascii("DDS "), 0);
    header[4] = 124;
    header[12] = 4;
    header[16] = 4;
    header[80] = 0x04;
    header.set(ascii("DXT1"), 84);
    return header;
}

describe("ImagePersistenceTest", () => {
    let temporary = "";

    beforeEach(() => {
        temporary = fs.mkdtempSync(path.join(os.tmpdir(), "vitral-image-"));
    });

    afterEach(() => {
        fs.rmSync(temporary, { recursive: true, force: true });
    });

    function file(name: string, content: Uint8Array): File {
        const fileName = path.join(temporary, name);
        fs.writeFileSync(fileName, content);
        return new File(fileName);
    }

    it("given_ppmWithComments_when_importing_then_readsItsRowsFromTheTop", () => {
        // 1. Arrange
        const header = ascii("P6\n# made by hand\n  # indented comment\n2 2\n255\n");
        const ppm = file("image.ppm", concatenated(header, Uint8Array.of(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12)));

        // Action
        const image = ImagePersistence.importRGB<RGBImageUncompressed>(ppm);

        // Assert
        // The first row of the file is the top one of the image (y = 0)
        expect(image.getXSize()).toBe(2);
        expect(image.getYSize()).toBe(2);
        expect(rgb(image, 0, 0)).toBe("1 2 3");
        expect(rgb(image, 1, 0)).toBe("4 5 6");
        expect(rgb(image, 0, 1)).toBe("7 8 9");
        expect(rgb(image, 1, 1)).toBe("10 11 12");
    });

    it("given_filesThatAreNotImages_when_importing_then_throwsOrGivesATestImage", () => {
        // 1. Arrange
        const other = file("image.xyz", Uint8Array.of(1, 2, 3));

        // Action
        const testImage = ImagePersistence.importRGB<RGBImageUncompressed>(other);

        // Assert
        expect(() => ImagePersistence.importRGBA(other)).toThrow(ImageNotRecognizedException);
        expect(() => ImagePersistence.importIndexedColor(other)).toThrow(ImageNotRecognizedException);
        expect(testImage.getXSize()).toBe(256);
        expect(testImage.getYSize()).toBe(256);
    });

    it("given_uncompressedTarga_when_importing_then_skipsItsTextAndColorMap", () => {
        // 1. Arrange
        // 24 bits, rows from the bottom, an identification text of 2 bytes
        // and a color map of 2 entries of 3 bytes that is not used
        const header = targaHeader(2, 1, 2, 2, 2, 2, 24, 0);
        const tga = file(
            "rgb.tga",
            concatenated(header, Uint8Array.of(0x69, 0x64, 9, 9, 9, 9, 9, 9, 3, 2, 1, 6, 5, 4, 9, 8, 7, 12, 11, 10)),
        );

        // Action
        const image = ImagePersistence.importRGB<RGBImageUncompressed>(tga);
        const imageRgba = ImagePersistence.importRGBA(tga)!;

        // Assert
        expect(rgb(image, 0, 1)).toBe("1 2 3");
        expect(rgb(image, 1, 1)).toBe("4 5 6");
        expect(rgb(image, 0, 0)).toBe("7 8 9");
        expect(rgb(image, 1, 0)).toBe("10 11 12");
        expect(rgba(imageRgba, 1, 0)).toBe("10 11 12 255");
    });

    it("given_runLengthTargaFromTheTop_when_importing_then_expandsItsPackets", () => {
        // 1. Arrange
        // 32 bits, rows from the top: a pixel repeated 3 times and 2 pixels
        const header = targaHeader(0, 0, 10, 0, 5, 1, 32, 0x28);
        const tga = file(
            "rle.tga",
            concatenated(header, Uint8Array.of(0x82, 3, 2, 1, 128, 0x01, 6, 5, 4, 255, 9, 8, 7, 0)),
        );
        const targa = new ImagePersistenceTarga();

        // Action
        const image = targa.importRGBAFromFile(tga);
        const imageRgb = targa.importRGBFromFile(tga);

        // Assert
        expect(targa.getXSize()).toBe(5);
        expect(targa.getYSize()).toBe(1);
        expect(targa.getPixelDepth()).toBe(32);
        expect(targa.getTexture()).toHaveLength(20);
        expect(rgba(image, 0, 0)).toBe("1 2 3 128");
        expect(rgba(image, 2, 0)).toBe("1 2 3 128");
        expect(rgba(image, 3, 0)).toBe("4 5 6 255");
        expect(rgba(image, 4, 0)).toBe("7 8 9 0");
        expect(rgb(imageRgb, 4, 0)).toBe("7 8 9");
    });

    it("given_unsupportedOrTruncatedTargas_when_importing_then_throwsImageNotRecognized", () => {
        // 1. Arrange
        const files = [
            file("mapped.tga", targaHeader(0, 1, 1, 0, 1, 1, 8, 0)),
            file("mappedrle.tga", targaHeader(0, 1, 9, 0, 1, 1, 8, 0)),
            file("gray.tga", targaHeader(0, 0, 3, 0, 1, 1, 8, 0)),
            file("grayrle.tga", targaHeader(0, 0, 11, 0, 1, 1, 8, 0)),
            file("unknown.tga", targaHeader(0, 0, 5, 0, 1, 1, 24, 0)),
            file("depth.tga", targaHeader(0, 0, 2, 0, 1, 1, 16, 0)),
            file("short.tga", concatenated(targaHeader(0, 0, 2, 0, 2, 2, 24, 0), Uint8Array.of(1, 2, 3))),
            file("shortrle.tga", concatenated(targaHeader(0, 0, 10, 0, 2, 2, 24, 0), Uint8Array.of(0x81, 1, 2, 3))),
            file("header.tga", Uint8Array.of(0, 0, 2)),
        ];
        const targa = new ImagePersistenceTarga();

        for (const tga of files) {
            // Action + Assert
            expect(() => targa.importRGBFromFile(tga), tga.getName().toString()).toThrow(ImageNotRecognizedException);
        }
    });

    it("given_ddsFiles_when_importing_then_keepsTheirCompressedBlocks", () => {
        // 1. Arrange
        const header = ddsHeader();
        header[16] = 8;
        header[87] = 0x35;
        const blocks = new Uint8Array(32);
        blocks[0] = 7;
        const dds = file("image.dds", concatenated(header, blocks));

        // Action
        const image = ImagePersistence.importRGB<RGBAImageCompressed>(dds);

        // Assert
        expect(image.getXSize()).toBe(8);
        expect(image.getYSize()).toBe(4);
        expect(image.getCompressionFormat()).toBe(RGBAImageCompressed.COMPRESSION_DXT5);
        expect([...new Uint8Array(image.getRawImage()!.buffer)]).toEqual([...blocks]);
    });

    it("given_wrongDdsFiles_when_importing_then_throwsImageNotRecognized", () => {
        // 1. Arrange
        const valid = concatenated(ddsHeader(), new Uint8Array(8));
        const signature = valid.slice();
        signature[3] = 0x58;
        const headerSize = valid.slice();
        headerSize[4] = 100;
        const noFourCC = valid.slice();
        noFourCC[80] = 0x40;
        const format = valid.slice();
        format[87] = 0x32;
        const blocks = valid.slice();
        blocks[16] = 8;
        const files = [
            file("short.dds", new Uint8Array(100)),
            file("signature.dds", signature),
            file("size.dds", headerSize),
            file("fourcc.dds", noFourCC),
            file("format.dds", format),
            file("blocks.dds", blocks),
        ];

        // Action
        const dxt1 = ImagePersistence.importRGB<RGBAImageCompressed>(file("valid.dds", valid));

        // Assert
        expect(dxt1.getCompressionFormat()).toBe(RGBAImageCompressed.COMPRESSION_DXT1);
        for (const dds of files) {
            expect(() => ImagePersistence.importRGB(dds), dds.getName().toString()).toThrow(
                ImageNotRecognizedException,
            );
        }
    });

    it("given_compressedDds_when_importingRgba_then_itsFirstRowIsTheFirstOneInMemory", () => {
        // 1. Arrange: the first row of the block has its first color, red, and the others the second one, blue
        const blocks = Uint8Array.of(0x00, 0xf8, 0x1f, 0x00, 0x00, 0x55, 0x55, 0x55);
        const dds = file("rows.dds", concatenated(ddsHeader(), blocks));

        // Action
        const image = ImagePersistence.importRGBA(dds)!;

        // Assert
        expect(image.getXSize()).toBe(4);
        expect(image.getYSize()).toBe(4);
        expect([...image.getRawImageDirectBuffer().slice(0, 4)]).toEqual([255, 0, 0, 255]);
        expect([...image.getRawImageDirectBuffer().slice(16, 20)]).toEqual([0, 0, 255, 255]);
        // The C++ port gives null
        expect(() => ImagePersistence.importRGBA(new File(path.join(temporary, "missing.dds")))).toThrow(
            ImageNotRecognizedException,
        );
    });

    it("given_ddsOfPlainColorsOrGrays_when_importing_then_isNotCompressed", () => {
        // 1. Arrange: 2 x 1 pixels of blue, green, red and alpha, and of 8 bits
        const colors = ddsHeader();
        colors[12] = 1;
        colors[16] = 2;
        colors[80] = 0x41;
        const grays = colors.slice();
        colors[88] = 32;
        colors[94] = 0xff;
        colors[97] = 0xff;
        colors[100] = 0xff;
        colors[107] = 0xff;
        grays[88] = 8;
        const data = Uint8Array.of(1, 2, 3, 4, 5, 6, 7, 8);

        // Action
        const color = ImagePersistence.importImage(file("colors.dds", concatenated(colors, data)));
        const gray = ImagePersistence.importRGBA(file("grays.dds", concatenated(grays, data)))!;

        // Assert
        expect(color).toBeInstanceOf(RGBAImageUncompressed);
        expect([...color.getRawImageDirectBuffer()!]).toEqual([3, 2, 1, 4, 7, 6, 5, 8]);
        expect([...gray.getRawImageDirectBuffer()]).toEqual([1, 1, 1, 255, 2, 2, 2, 255]);
    });

    it("given_image_when_exportingBmp_then_writesItsRowsFromTheBottomPaddedTo4Bytes", () => {
        // 1. Arrange
        const image = new RGBImageUncompressed();
        image.init(3, 2);
        image.putPixel(0, 0, 1, 2, 3);
        image.putPixel(2, 1, 4, 5, 6);
        const bmp = new File(path.join(temporary, "image.bmp"));

        // Action
        const exported = ImagePersistence.exportBMP(bmp, image);
        const exportedNull = ImagePersistence.exportBMP(bmp, null);
        const exportedToFolder = ImagePersistence.exportBMP(new File(temporary), image);

        // Assert
        const data = new Uint8Array(fs.readFileSync(path.join(temporary, "image.bmp")));
        expect(exported).toBe(true);
        expect(exportedNull).toBe(false);
        expect(exportedToFolder).toBe(false);
        expect(data.length).toBe(54 + 2 * 12);
        expect(int32LE(data, 2)).toBe(78);
        expect(int32LE(data, 18)).toBe(3);
        expect(int32LE(data, 22)).toBe(2);
        expect(int32LE(data, 34)).toBe(24);
        // The bottom row (y = 1), as blue, green and red, then 3 zeros
        expect([...data.slice(54, 66)]).toEqual([0, 0, 0, 0, 0, 0, 6, 5, 4, 0, 0, 0]);
        expect([...data.slice(66, 69)]).toEqual([3, 2, 1]);
    });

    it("given_image_when_exportingPnm_then_writesItsGrayLevelsFromTheTop", () => {
        // 1. Arrange
        const image = new IndexedColorImageUncompressed();
        image.init(2, 1);
        image.putPixel(0, 0, 10);
        image.putPixel(1, 0, 200);
        const pnm = new File(path.join(temporary, "image.pnm"));

        // Action
        const exported = ImagePersistence.exportPNM(pnm, image);
        const exportedNull = ImagePersistence.exportPNM(pnm, null);

        // Assert
        const data = new Uint8Array(fs.readFileSync(path.join(temporary, "image.pnm")));
        const text = new TextDecoder("latin1").decode(data);
        expect(exported).toBe(true);
        expect(exportedNull).toBe(false);
        expect(text.startsWith("P5\n# Image generated by VitralSDK")).toBe(true);
        expect(text).toContain("\n2 1\n255\n");
        expect(data[data.length - 2]).toBe(10);
        expect(data[data.length - 1]).toBe(200);
    });

    it("given_noHelperForAFormat_when_exporting_then_writesNothing", () => {
        // 1. Arrange
        const image = new RGBImageUncompressed();
        image.init(1, 1);
        const gif = new File(path.join(temporary, "image.gif"));
        const jpg = new File(path.join(temporary, "image.jpg"));
        const stream = new ByteArrayOutputStream();

        // Action
        const gifExported = ImagePersistence.exportGIF(gif, image);
        const jpgExported = ImagePersistence.exportJPG(jpg, image);
        ImagePersistence.exportJPG(stream, image);

        // Assert
        expect(gifExported).toBe(false);
        expect(jpgExported).toBe(false);
        expect(fs.existsSync(path.join(temporary, "image.jpg"))).toBe(false);
        expect(stream.size()).toBe(0);
    });

    it("given_indexedImage_when_exportingPng8bitIndexed_then_writesItsPaletteAndIndexes", () => {
        // 1. Arrange
        // The color i is (10 i, 255 - i, 7); the index 200 is beyond the palette
        const palette = new RGBColorPalette();
        palette.init(5);
        for (let i = 0; i < 5; i++) {
            palette.setColorAt(i, (10 * i) / 255.0, (255 - i) / 255.0, 7 / 255.0);
        }
        const image = new IndexedColorImageUncompressed(palette);
        image.init(3, 2);
        [0, 1, 2, 3, 4, 200].forEach((index, i) => image.putPixel(i % 3, Math.trunc(i / 3), index));
        const png = new File(path.join(temporary, "indexed.png"));
        const stream = new ByteArrayOutputStream();

        // Action
        const exportedToFile = ImagePersistence.exportPNG_8bitIndexed(png, image);
        const exported = ImagePersistence.exportPNG_8bitIndexed(stream, image);
        const imported = ImagePersistence.importRGB<RGBImageUncompressed>(png);

        // Assert
        // The signature, IHDR (8 bits, color type 3), then PLTE with its 5 colors
        const data = stream.toByteArray();
        expect(exportedToFile).toBe(true);
        expect(exported).toBe(true);
        expect(new Uint8Array(fs.readFileSync(path.join(temporary, "indexed.png")))).toEqual(Uint8Array.from(data));
        expect(data[24]).toBe(8);
        expect(data[25]).toBe(3);
        expect(data[36]).toBe(15);
        expect(new TextDecoder("latin1").decode(Uint8Array.from(data).subarray(37, 41))).toBe("PLTE");
        for (let i = 0; i < 5; i++) {
            expect(Array.from(data.subarray(41 + 3 * i, 44 + 3 * i), (v) => v & 0xff)).toEqual([10 * i, 255 - i, 7]);
        }
        expect(imported.getXSize()).toBe(3);
        expect(imported.getYSize()).toBe(2);
        expect(rgb(imported, 0, 0)).toBe("0 255 7");
        expect(rgb(imported, 1, 0)).toBe("10 254 7");
        expect(rgb(imported, 2, 0)).toBe("20 253 7");
        expect(rgb(imported, 0, 1)).toBe("30 252 7");
        expect(rgb(imported, 1, 1)).toBe("40 251 7");
        expect(rgb(imported, 2, 1)).toBe("40 251 7");
    });

    it("given_grayPalettes_when_exportingPng8bitIndexed_then_keepsUpTo256Colors", () => {
        // 1. Arrange
        // Without a palette, the image has the 256 gray levels; the other one has 300 colors
        const large = new RGBColorPalette();
        large.init(300);

        for (const image of [new IndexedColorImageUncompressed(), new IndexedColorImageUncompressed(large)]) {
            image.init(1, 1);
            const stream = new ByteArrayOutputStream();

            // Action
            const exported = ImagePersistence.exportPNG_8bitIndexed(stream, image);

            // Assert
            const data = stream.toByteArray();
            expect(exported).toBe(true);
            expect(data[25]).toBe(3);
            expect((data[35]! & 0xff) * 256 + (data[36]! & 0xff)).toBe(768);
        }
    });

    it("given_noPixelsOrColors_when_exportingPng8bitIndexed_then_writesNothing", () => {
        // 1. Arrange
        const withoutPixels = new IndexedColorImageUncompressed();
        const empty = new RGBColorPalette();
        empty.init(0);
        const withoutColors = new IndexedColorImageUncompressed(empty);
        withoutColors.init(1, 1);
        const stream = new ByteArrayOutputStream();

        // Action and assert
        expect(ImagePersistence.exportPNG_8bitIndexed(stream, null)).toBe(false);
        expect(ImagePersistence.exportPNG_8bitIndexed(stream, withoutPixels)).toBe(false);
        expect(ImagePersistence.exportPNG_8bitIndexed(stream, withoutColors)).toBe(false);
        expect(stream.size()).toBe(0);
    });
});
