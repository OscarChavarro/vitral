import * as fs from "node:fs";
import * as os from "node:os";
import * as path from "node:path";
import { afterEach, beforeEach, describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "@vitral/base/java/io/ByteArrayInputStream";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { ImagePersistenceRgbe } from "@vitral/base/vsdk/toolkit/io/image/ImagePersistenceRgbe";
import { RGBImageFloatUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageFloatUncompressed";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import { RGBPixel } from "@vitral/base/vsdk/toolkit/media/image/RGBPixel";
import { File } from "../../../../../main/java/io/File.js";
import { ImagePersistence } from "../../../../../main/vsdk/toolkit/io/image/ImagePersistence.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/io/image/ImagePersistenceRgbeTest.java`.

Exercises the high dynamic range float image, the RGBE (Radiance) persistence
and the stream versions of the PPM exporter, as the C++ port's
ImagePersistenceRgbeTest.cpp does.

It lives in `@vitral/fs` because two of its cases write files, through the
`java.io.File` flavors of `ImagePersistence` that only this package has.
JUnit's `@TempDir` is a directory made with `fs.mkdtempSync` before each case
and removed after it; AssertJ's `isCloseTo(e, within(t))` is |a - e| <= t.
*/
describe("ImagePersistenceRgbeTest", () => {
    let temporaryDirectory = "";

    beforeEach(() => {
        temporaryDirectory = fs.mkdtempSync(path.join(os.tmpdir(), "vitral-rgbe-"));
    });

    afterEach(() => {
        fs.rmSync(temporaryDirectory, { recursive: true, force: true });
    });

    const expectCloseTo = (actual: number, expected: number, tolerance: number, description = ""): void => {
        expect(Math.abs(actual - expected), description).toBeLessThanOrEqual(tolerance);
    };

    /// Deterministic pseudo random values in a wide dynamic range
    const wideRangeValue = (seed: number): number => {
        const hash = Number((BigInt(seed) * 2654435761n) & 0xffffffffn);
        const unit = (hash % 10007) / 10007.0;
        return unit * 2 ** ((hash % 41) - 20);
    };

    const wideRangeImage = (width: number, height: number): RGBImageFloatUncompressed => {
        const image = new RGBImageFloatUncompressed();
        image.init(width, height);
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                const i = 3 * (y * width + x);
                if (x % 7 < 3) {
                    // Runs of equal pixels, for the run length encoding
                    image.putPixel(x, y, 0.25, 0.5, 2.0);
                } else {
                    image.putPixel(x, y, wideRangeValue(i), wideRangeValue(i + 1), wideRangeValue(i + 2));
                }
            }
        }
        return image;
    };

    const assertRgbeClose = (expected: RGBImageFloatUncompressed, actual: RGBImageFloatUncompressed): void => {
        expect(actual.getXSize()).toBe(expected.getXSize());
        expect(actual.getYSize()).toBe(expected.getYSize());
        for (let y = 0; y < expected.getYSize(); y++) {
            for (let x = 0; x < expected.getXSize(); x++) {
                const e: ColorRgb = expected.getPixel(x, y);
                const a: ColorRgb = actual.getPixel(x, y);
                // The mantissas share the exponent of the largest component
                const largest = Math.max(e.getR(), Math.max(e.getG(), e.getB()));
                const tolerance = largest / 128.0;
                expectCloseTo(a.getR(), e.getR(), tolerance, `pixel ${x}, ${y}`);
                expectCloseTo(a.getG(), e.getG(), tolerance, `pixel ${x}, ${y}`);
                expectCloseTo(a.getB(), e.getB(), tolerance, `pixel ${x}, ${y}`);
            }
        }
    };

    const headerLength = (bytes: Uint8Array, lines: number): number => {
        let end = 0;
        for (let found = 0; end < bytes.length && found < lines; end++) {
            if (bytes[end] === 0x0a) {
                found++;
            }
        }
        return end;
    };

    const unsigned = (bytes: Uint8Array, offset: number, length: number): number[] => {
        const values: number[] = [];
        for (let k = 0; k < length; k++) {
            values.push(bytes[offset + k]! & 0xff);
        }
        return values;
    };

    const concatenate = (header: string, pixels: number[]): Uint8Array => {
        const head = Uint8Array.from(header, (c) => c.charCodeAt(0) & 0xff);
        const bytes = new Uint8Array(head.length + pixels.length);
        bytes.set(head, 0);
        for (let k = 0; k < pixels.length; k++) {
            bytes[head.length + k] = pixels[k]! & 0xff;
        }
        return bytes;
    };

    it("given_floatImage_when_accessed_then_keepsUnboundedComponentsAndClampsRgbPixels", () => {
        // 1. Arrange
        const image = new RGBImageFloatUncompressed();

        // Action
        const isInitialized = image.init(2, 1);

        // Assert
        expect(isInitialized).toBe(true);
        expect(image.getPixel(1, 0).getG()).toBe(0.0);

        // Action
        image.putPixel(0, 0, 1500.25, -3.0, 0.5);
        const color = image.getPixel(0, 0);

        const pixel = new RGBPixel();

        // Assert
        image.getPixelRgb(0, 0, pixel);
        expect(color.getR()).toBe(1500.25);
        expect(color.getG()).toBe(-3.0);
        expect(color.getB()).toBe(0.5);
        expect(pixel.getR() & 0xff).toBe(255);
        expect(pixel.getG() & 0xff).toBe(0);
        expect(pixel.getB() & 0xff).toBe(127);

        // Action
        pixel.setR(-1); // (byte)255
        pixel.setG(0);
        pixel.setB(51); // (byte)51
        image.putPixelRgb(1, 0, pixel);

        // Assert
        expect(image.getPixel(1, 0).getR()).toBe(1.0);
        expectCloseTo(image.getPixel(1, 0).getB(), 0.2, 1e-15);
    });

    it("given_narrowImage_when_exported_then_writesRadianceHeaderAndSharedExponentPixels", () => {
        // 1. Arrange
        const image = new RGBImageFloatUncompressed();
        image.init(2, 1);
        image.putPixel(0, 0, 1.0, 0.5, 0.0);
        image.putPixel(1, 0, 0.0, 0.0, 0.0);

        const os = new ByteArrayOutputStream();

        const expectedHeader =
            "#?RADIANCE\n" +
            "# Image generated by VitralSDK (https://github.com/OscarChavarro/vitral)\n" +
            "FORMAT=32-bit_rle_rgbe\n" +
            "\n" +
            "-Y 1 +X 2\n";
        const length = expectedHeader.length;

        // Action
        const isExported = ImagePersistenceRgbe.exportRgbe(os, image);

        // Assert
        const bytes = os.toByteArray();
        expect(isExported).toBe(true);
        expect(bytes.length).toBe(length + 8);
        expect(new TextDecoder("ascii").decode(bytes.subarray(0, headerLength(bytes, 5)))).toBe(expectedHeader);

        // A scanline narrower than 8 pixels is flat: 1.0 = (127.99995 / 256) * 2^1
        expect(unsigned(bytes, length, 8)).toEqual([127, 63, 0, 129, 0, 0, 0, 0]);
    });

    it("given_wideConstantImage_when_exported_then_runLengthEncodesScanlines", () => {
        // 1. Arrange
        const image = new RGBImageFloatUncompressed();
        image.init(100, 2);
        for (let y = 0; y < 2; y++) {
            for (let x = 0; x < 100; x++) {
                image.putPixel(x, y, 1.0, 0.5, 0.0);
            }
        }

        const os = new ByteArrayOutputStream();

        // Action
        const isExported = ImagePersistenceRgbe.exportRgbe(os, image);

        // Assert
        const bytes = os.toByteArray();
        const header = headerLength(bytes, 5);
        expect(isExported).toBe(true);
        // Per scanline: the 4 byte marker, and one run of 100 pixels (2 bytes) per component
        expect(bytes.length).toBe(header + 2 * (4 + 4 * 2));
        expect(unsigned(bytes, header, 12)).toEqual([2, 2, 0, 100, 228, 127, 228, 63, 228, 0, 228, 129]);
    });

    it("given_encodedAndFlatScanlines_when_roundTripped_then_valuesAreKept", () => {
        // 1. Arrange
        const widths = [5, 8, 37, 300];

        // Action / Assert
        for (const width of widths) {
            const image = wideRangeImage(width, 3);
            const os = new ByteArrayOutputStream();
            expect(ImagePersistenceRgbe.exportRgbe(os, image)).toBe(true);

            const is = new ByteArrayInputStream(os.toByteArray());
            const imported = ImagePersistenceRgbe.importRgbe(is);
            expect(imported, `width ${width}`).not.toBeNull();
            assertRgbeClose(image, imported!);
            expect(is.read(), `width ${width}`).toBe(-1);
        }
    });

    it("given_blackAndNegativeComponents_when_exported_then_storesThemAsZero", () => {
        // 1. Arrange
        const image = new RGBImageFloatUncompressed();
        image.init(3, 1);
        image.putPixel(0, 0, 0.0, 0.0, 0.0);
        image.putPixel(1, 0, -1.0, -2.0, -0.5);
        image.putPixel(2, 0, -1.0, 4.0, 0.0);

        const os = new ByteArrayOutputStream();

        // Action
        const isExported = ImagePersistenceRgbe.exportRgbe(os, image);
        const imported = ImagePersistenceRgbe.importRgbe(new ByteArrayInputStream(os.toByteArray()));

        // Assert
        // As in Radiance, a zero mantissa decodes to half a step of the exponent
        const mixed = imported!.getPixel(2, 0);
        expect(isExported).toBe(true);
        expect(imported).not.toBeNull();
        for (let x = 0; x < 2; x++) {
            const color = imported!.getPixel(x, 0);
            expect(color.getR()).toBe(0.0);
            expect(color.getG()).toBe(0.0);
            expect(color.getB()).toBe(0.0);
        }
        expectCloseTo(mixed.getR(), 0.0, 4.0 / 128.0);
        expectCloseTo(mixed.getG(), 4.0, 4.0 / 128.0);
        expectCloseTo(mixed.getB(), 0.0, 4.0 / 128.0);
    });

    it("given_infiniteAndTooLargeComponents_when_exported_then_saturates", () => {
        // 1. Arrange
        const image = new RGBImageFloatUncompressed();
        image.init(2, 1);
        image.putPixel(0, 0, Number.POSITIVE_INFINITY, 1.0, -2.0);
        image.putPixel(1, 0, 1e300, 0.0, 0.0);

        const os = new ByteArrayOutputStream();

        // Action
        const isExported = ImagePersistenceRgbe.exportRgbe(os, image);

        // Assert
        const bytes = os.toByteArray();
        expect(isExported).toBe(true);
        expect(bytes.length).toBeGreaterThanOrEqual(8);
        expect(unsigned(bytes, bytes.length - 8, 8)).toEqual([255, 255, 255, 255, 255, 255, 255, 255]);
    });

    it("given_oldRunLengthRepeats_when_imported_then_repeatsThePreviousPixel", () => {
        // 1. Arrange
        // A pixel, then a repeat count of 3, then another pixel
        const bytes = concatenate(
            "#?RGBE\nFORMAT=32-bit_rle_rgbe\n\n-Y 1 +X 5\n",
            [128, 64, 32, 129, 1, 1, 1, 3, 0, 0, 0, 0],
        );

        // Action
        const imported = ImagePersistenceRgbe.importRgbe(new ByteArrayInputStream(bytes));

        // Assert
        expect(imported).not.toBeNull();
        for (let x = 0; x < 4; x++) {
            expect(imported!.getPixel(x, 0).getR(), `pixel ${x}`).toBe(128.5 / 128.0);
            expect(imported!.getPixel(x, 0).getB(), `pixel ${x}`).toBe(32.5 / 128.0);
        }
        expect(imported!.getPixel(4, 0).getR()).toBe(0.0);
    });

    it("given_streamsThatAreNotRgbe_when_imported_then_returnsNull", () => {
        // 1. Arrange
        const ppm = concatenate("P6\n2 1\n255\n", [1, 2, 3, 4, 5, 6]);

        // Action
        const firstImportedImage = ImagePersistenceRgbe.importRgbe(new ByteArrayInputStream(ppm));

        const truncated = concatenate("#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 2 +X 3\n", [1, 2]);
        const secondImportedImage = ImagePersistenceRgbe.importRgbe(new ByteArrayInputStream(truncated));

        // Assert
        expect(firstImportedImage).toBeNull();
        expect(secondImportedImage).toBeNull();
    });

    it("given_file_when_roundTrippedThroughFrontEnd_then_valuesAreKept", () => {
        // 1. Arrange
        const image = wideRangeImage(64, 4);
        const file = new File(path.join(temporaryDirectory, "vitral_rgbe_round_trip.hdr"));

        // Action
        const isExported = ImagePersistence.exportRGBE(file, image);

        const imported = ImagePersistence.importRGBE(file);

        // Assert
        expect(isExported).toBe(true);
        expect(imported).not.toBeNull();
        assertRgbeClose(image, imported!);
    });

    it("given_image_when_exportedAsPpmToStream_then_matchesExportToFile", () => {
        // 1. Arrange
        const image = new RGBImageUncompressed();
        image.init(3, 2);
        image.putPixel(0, 0, -1, 0, 0); // (byte)255
        image.putPixel(2, 1, 0, -128, -56); // (byte)128, (byte)200

        const file = new File(path.join(temporaryDirectory, "vitral_ppm_stream.ppm"));

        const os = new ByteArrayOutputStream();

        // Action
        const isFileExported = ImagePersistence.exportPPM(file, image);
        const fileBytes = new Uint8Array(fs.readFileSync(file.getPath().toString()));
        const isSecondExported = ImagePersistence.exportPPM(os, image);

        // Assert
        const bytes = os.toByteArray();
        expect(isFileExported).toBe(true);
        expect(isSecondExported).toBe(true);
        expect(bytes).toEqual(fileBytes);

        // Action
        // Header, then the rows from the top (y = 0)
        const header = headerLength(bytes, 4);

        // Assert
        expect(bytes.length).toBe(header + 18);
        expect(bytes[header]! & 0xff).toBe(255);
        expect(bytes[header + 9 + 6 + 1]! & 0xff).toBe(128);
        expect(bytes[header + 9 + 6 + 2]! & 0xff).toBe(200);
    });
});
