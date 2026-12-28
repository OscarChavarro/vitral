import { describe, expect, it } from "vitest";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { ImageNotRecognizedException } from "@vitral/base/vsdk/toolkit/io/image/ImageNotRecognizedException";
import { ImagePersistenceRaw } from "@vitral/base/vsdk/toolkit/io/image/ImagePersistenceRaw";
import { ImagePersistenceDds } from "@vitral/base/vsdk/toolkit/io/image/dds/ImagePersistenceDds";
import { ImagePersistenceExr } from "@vitral/base/vsdk/toolkit/io/image/exr/ImagePersistenceExr";
import { HalfFloatMipmaps } from "@vitral/base/vsdk/toolkit/media/image/HalfFloatMipmaps";
import type { Image } from "@vitral/base/vsdk/toolkit/media/image/Image";
import { RGBAImageCompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageCompressed";
import type { RGBAImageHDRUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageHDRUncompressed";
import { RGBAPixelHDR } from "@vitral/base/vsdk/toolkit/media/image/RGBAPixelHDR";
import { ImagePersistenceTarga } from "../../../../../main/vsdk/toolkit/io/image/ImagePersistenceTarga.js";

// The readers of images from any source of bytes: here, from the memory.

const EXR_WIDTH = 3;
const EXR_HEIGHT = 2;

function openBytes(bytes: Uint8Array): FilePersistenceElement {
    return FilePersistenceElement.ofBytes(bytes);
}

function addNumber(bytes: number[], number: number, count: number): void {
    for (let i = 0; i < count; i++) {
        bytes.push(Math.floor(number / 2 ** (8 * i)) & 0xff);
    }
}

function addBytes(bytes: number[], text: string): void {
    for (const character of text) {
        bytes.push(character.charCodeAt(0));
    }
}

function pixelsOf(image: Image | null): number[] {
    return Array.from(image!.getRawImageDirectBuffer()!);
}

function createTarga(
    type: number,
    width: number,
    height: number,
    depth: number,
    descriptor: number,
    data: number[],
): Uint8Array {
    const header = new Array<number>(18).fill(0);
    header[2] = type;
    header[12] = width;
    header[14] = height;
    header[16] = depth;
    header[17] = descriptor;
    return Uint8Array.from([...header, ...data]);
}

function readTarga(bytes: Uint8Array): Image {
    return new ImagePersistenceTarga().importImage(openBytes(bytes), "test.tga");
}

function createDds(width: number, height: number, levelCount: number, code: string, dataSize: number): Uint8Array {
    const bytes: number[] = [];
    addBytes(bytes, "DDS ");
    addNumber(bytes, 124, 4);
    addNumber(bytes, 0, 4);
    addNumber(bytes, height, 4);
    addNumber(bytes, width, 4);
    addNumber(bytes, 0, 4);
    addNumber(bytes, 0, 4);
    addNumber(bytes, levelCount, 4);
    while (bytes.length < 76) bytes.push(0);
    addNumber(bytes, 32, 4);
    addNumber(bytes, 4, 4);
    addBytes(bytes, code);
    while (bytes.length < 128) bytes.push(0);
    for (let i = 0; i < dataSize; i++) {
        bytes.push(i);
    }
    return Uint8Array.from(bytes);
}

function addText(bytes: number[], text: string): void {
    addBytes(bytes, text);
    bytes.push(0);
}

function addAttribute(bytes: number[], name: string, kind: string, length: number): void {
    addText(bytes, name);
    addText(bytes, kind);
    addNumber(bytes, length, 4);
}

function exrValue(x: number, y: number, channel: number): number {
    return 100 * channel + 10 * y + x;
}

/** A picture without compression, whose channels are in the order of their names. */
function createExr(): Uint8Array {
    const bytes: number[] = [];
    addNumber(bytes, 0x01312f76, 4);
    addNumber(bytes, 2, 4);
    addAttribute(bytes, "channels", "chlist", 3 * 18 + 1);
    for (const name of ["B", "G", "R"]) {
        addText(bytes, name);
        addNumber(bytes, 1, 4);
        addNumber(bytes, 0, 4);
        addNumber(bytes, 1, 4);
        addNumber(bytes, 1, 4);
    }
    addNumber(bytes, 0, 1);
    addAttribute(bytes, "compression", "compression", 1);
    addNumber(bytes, 0, 1);
    addAttribute(bytes, "dataWindow", "box2i", 16);
    addNumber(bytes, 0, 4);
    addNumber(bytes, 0, 4);
    addNumber(bytes, EXR_WIDTH - 1, 4);
    addNumber(bytes, EXR_HEIGHT - 1, 4);
    addAttribute(bytes, "lineOrder", "lineOrder", 1);
    addNumber(bytes, 0, 1);
    addNumber(bytes, 0, 1);
    const blockLength = 8 + 6 * EXR_WIDTH;
    const start = bytes.length + 8 * EXR_HEIGHT;
    for (let y = 0; y < EXR_HEIGHT; y++) {
        addNumber(bytes, start + y * blockLength, 4);
        addNumber(bytes, 0, 4);
    }
    for (let y = 0; y < EXR_HEIGHT; y++) {
        addNumber(bytes, y, 4);
        addNumber(bytes, 6 * EXR_WIDTH, 4);
        for (let channel = 2; channel >= 0; channel--) {
            for (let x = 0; x < EXR_WIDTH; x++) {
                addNumber(bytes, exrValue(x, y, channel), 2);
            }
        }
    }
    return Uint8Array.from(bytes);
}

function readExr(bytes: Uint8Array): RGBAImageHDRUncompressed | null {
    return ImagePersistenceExr.importRGBAHDR(openBytes(bytes), "test.exr");
}

describe("ImageReadersTest", () => {
    it("given targa of colors when imported then the red is first and the bottom row too", () => {
        // 1. Arrange: from the bottom, blue first
        const file = createTarga(2, 1, 2, 24, 0, [3, 2, 1, 6, 5, 4]);
        const fromTop = createTarga(2, 1, 2, 24, 0x20, [6, 5, 4, 3, 2, 1]);

        // Action
        const image = readTarga(file);
        const other = readTarga(fromTop);

        // Assert
        expect(image.getBytesPerPixel()).toBe(3);
        expect(pixelsOf(image)).toEqual([1, 2, 3, 4, 5, 6]);
        expect(pixelsOf(other)).toEqual(pixelsOf(image));
    });

    it("given gray targas when imported then they keep their channels", () => {
        // Action
        const gray = readTarga(createTarga(3, 1, 2, 8, 0, [7, 9]));
        const grayAlpha = readTarga(createTarga(3, 1, 2, 16, 8, [7, 8, 9, 10]));

        // Assert
        expect(gray.getBytesPerPixel()).toBe(1);
        // The gray images begin with the top row
        expect(pixelsOf(gray)).toEqual([9, 7]);
        expect(grayAlpha.getBytesPerPixel()).toBe(2);
        expect(pixelsOf(grayAlpha)).toEqual([7, 8, 9, 10]);
    });

    it("given runs in a targa when imported then they are repeated", () => {
        // 1. Arrange: three equal pixels, and one alone
        const data = [0x82, 3, 2, 1, 4, 0x00, 30, 20, 10, 40];

        // Action
        const image = readTarga(createTarga(10, 4, 1, 32, 8, data));

        // Assert
        expect(pixelsOf(image)).toEqual([1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4, 10, 20, 30, 40]);
    });

    // As in Java, the readers of Targa throw where the C++ ones give null
    it("given a targa cut short when imported then there is no image", () => {
        const plain = createTarga(2, 2, 2, 24, 0, new Array<number>(12).fill(5));
        const runs = createTarga(10, 4, 1, 32, 8, [0x82, 3, 2, 1, 4, 0x00, 30, 20, 10, 40]);
        for (const whole of [plain, runs]) {
            for (let length = 0; length < whole.length; length++) {
                expect(() => readTarga(whole.slice(0, length)), "length " + length).toThrow(
                    ImageNotRecognizedException,
                );
            }
        }
    });

    it("given a run beyond the end of a targa when imported then the rest is not used", () => {
        // Action
        const image = readTarga(createTarga(10, 1, 1, 24, 0, [0x85, 3, 2, 1]));

        // Assert
        expect(pixelsOf(image)).toEqual([1, 2, 3]);
    });

    it("given raw bytes when imported then the first row is the top", () => {
        // 1. Arrange
        const bytes = Uint8Array.of(1, 2, 3, 4, 5, 6);

        // Action
        const colors = ImagePersistenceRaw.importImage(openBytes(bytes), "test.raw", 1, 2, 3);
        const gray = ImagePersistenceRaw.importImage(openBytes(bytes), "test.raw", 2, 3, 1);
        const wrong = ImagePersistenceRaw.importImage(openBytes(bytes), "test.raw", 2, 2, 1);

        // Assert
        expect(pixelsOf(colors)).toEqual([4, 5, 6, 1, 2, 3]);
        expect(pixelsOf(gray)).toEqual([1, 2, 3, 4, 5, 6]);
        expect(wrong).toBeNull();
    });

    it("given a compressed dds with levels when imported then all of them are there", () => {
        // 1. Arrange: 8 x 4, 4 x 2, 2 x 1 and 1 x 1: 2, 1, 1 and 1 blocks
        const bytes = createDds(8, 4, 4, "DXT1", 40);

        // Action
        const levels = ImagePersistenceDds.importLevels(openBytes(bytes), "test.dds");

        // Assert
        expect(levels).toHaveLength(4);
        const sides = [
            [8, 4, 16],
            [4, 2, 8],
            [2, 1, 8],
            [1, 1, 8],
        ] as const;
        let first = 0;
        for (let i = 0; i < 4; i++) {
            const level = levels[i]!;
            expect(level.getXSize()).toBe(sides[i]![0]);
            expect(level.getYSize()).toBe(sides[i]![1]);
            expect(level.getCompressedDataSize()).toBe(sides[i]![2]);
            expect(level.getCompressionFormat()).toBe(RGBAImageCompressed.COMPRESSION_DXT1);
            expect(level.getRawImageDirectBuffer()![0]).toBe(first);
            first += sides[i]![2];
        }
    });

    it("given a dds cut short or of floats when levels are imported then there are none", () => {
        // 1. Arrange
        const whole = createDds(8, 4, 4, "DXT5", 80);
        const cut = whole.slice(0, whole.length - 1);
        const floats = createDds(2, 2, 1, "\x72\0\0\0", 16);

        // Action
        const all = ImagePersistenceDds.importLevels(openBytes(whole), "whole.dds");
        const some = ImagePersistenceDds.importLevels(openBytes(cut), "cut.dds");
        const none = ImagePersistenceDds.importLevels(openBytes(floats), "floats.dds");

        // Assert
        expect(all).toHaveLength(4);
        expect(some).toHaveLength(0);
        expect(none).toHaveLength(0);
    });

    it("given a dds of floats when read by levels then its bytes are given", () => {
        // 1. Arrange
        const bytes = createDds(2, 2, 1, "\x72\0\0\0", 16);
        const reader = new ImagePersistenceDds();

        // Action
        const opened = reader.open(openBytes(bytes), "floats.dds");
        const level = reader.readLevel();

        // Assert
        expect(opened).toBe(true);
        expect(reader.getFormat()).toBe(ImagePersistenceDds.FLOATS);
        expect(reader.isCompressed()).toBe(false);
        expect(level).toHaveLength(16);
        expect(level![15]).toBe(15);
        expect(reader.readLevel()).toBeNull();
        reader.close();
    });

    it("given an exr when imported then its half floats are in their places", () => {
        // Action
        const image = readExr(createExr())!;

        // Assert
        expect(image).not.toBeNull();
        expect(image.getXSize()).toBe(EXR_WIDTH);
        expect(image.getYSize()).toBe(EXR_HEIGHT);
        for (let y = 0; y < EXR_HEIGHT; y++) {
            for (let x = 0; x < EXR_WIDTH; x++) {
                const pixel = new RGBAPixelHDR();
                image.getPixel(x, y, pixel);
                expect(pixel.getR()).toBe(exrValue(x, y, 0));
                expect(pixel.getG()).toBe(exrValue(x, y, 1));
                expect(pixel.getB()).toBe(exrValue(x, y, 2));
                expect(pixel.getA()).toBe(HalfFloatMipmaps.ONE);
            }
        }
    });

    it("given a damaged exr when imported then nothing is read out of place", () => {
        const whole = createExr();
        for (let length = 1; length < whole.length; length++) {
            expect(readExr(whole.slice(0, length)), "length " + length).toBeNull();
        }
        // Whatever comes out of these ones, but an exception
        for (let i = 0; i < whole.length; i++) {
            const damaged = whole.slice();
            damaged[i] = 0xff;
            readExr(damaged);
        }
    });
});
