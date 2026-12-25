// Port of java/base/src/test/vsdk/toolkit/render/raster/VgaTextScreenDumpTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import type { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";
import { VgaFont } from "vsdk/toolkit/media/font/VgaFont.js";
import { VgaTextScreenDump } from "vsdk/toolkit/render/raster/VgaTextScreenDump.js";

const A = "A".charCodeAt(0);
const SPACE = " ".charCodeAt(0);

function createFont(): VgaFont {
    const rows = new Uint8Array(VgaFont.GLYPHS * 2);
    rows[A * 2 + 1] = 0x80;
    return new VgaFont(rows, 2);
}

function createDump(): VgaTextScreenDump {
    const bytes = new Uint8Array(VgaTextScreenDump.SIZE);
    for (let i = 0; i < bytes.length; i += 2) {
        bytes[i] = SPACE;
        bytes[i + 1] = 0x07;
    }
    const cell = 2 * (24 * VgaTextScreenDump.COLUMNS + 79);
    bytes[cell] = A;
    bytes[cell + 1] = 0x9e;
    return new VgaTextScreenDump(bytes);
}

function rgbAt(image: RGBImageUncompressed, x: number, y: number): number {
    const p = image.getPixel(x, y);
    return ((p.getR() & 0xff) << 16) | ((p.getG() & 0xff) << 8) | (p.getB() & 0xff);
}

/**
The image of a screen of text of the VGA, with a font of 2 rows in which the
glyph of 'A' has only its left pixel in its second row: the screen is all
spaces, gray on black, but a blinking 'A' yellow on blue in the column 79 of
the row 24.
*/
describe("VgaTextScreenDumpTest", () => {
    it("given_dump_when_cellsRead_then_theirCharactersAndColors", () => {
        // Arrange
        const dump = createDump();

        // Action and assert
        expect(dump.getCharacter(79, 24)).toBe(A);
        expect(dump.getForeground(79, 24)).toBe(0x0e);
        expect(dump.getBackground(79, 24)).toBe(1);
        expect(dump.isBlinking(79, 24)).toBe(true);
        expect(dump.getCharacter(0, 0)).toBe(SPACE);
        expect(dump.isBlinking(0, 0)).toBe(false);
        expect(() => new VgaTextScreenDump(new Uint8Array(3999))).toThrow(IllegalArgumentException);
    });

    it("given_dumpAndFont_when_imageComputed_then_glyphsInTheirColors", () => {
        // Arrange
        const dump = createDump();
        const font = createFont();

        // Action
        const shown = dump.computeImage(font, true);
        const hidden = dump.computeImage(font, false);

        // Assert
        expect(shown.getXSize()).toBe(640);
        expect(shown.getYSize()).toBe(50);
        expect(rgbAt(shown, 632, 49)).toBe(0xffff55);
        expect(rgbAt(shown, 632, 48)).toBe(0x0000aa);
        expect(rgbAt(shown, 633, 49)).toBe(0x0000aa);
        expect(rgbAt(shown, 0, 0)).toBe(0x000000);
        expect(rgbAt(hidden, 632, 49)).toBe(0x0000aa);
    });

    it("given_viewport_when_scaled_then_largestWholeFactorCentered", () => {
        // Action and assert
        expect(VgaTextScreenDump.getScale(640, 400, 1920, 1080)).toBe(2);
        expect(VgaTextScreenDump.getScale(640, 400, 2560, 1600)).toBe(4);
        expect(VgaTextScreenDump.getScale(640, 400, 500, 300)).toBe(1);
        expect(VgaTextScreenDump.getOffset(640, 2, 1920)).toBe(320);
        expect(VgaTextScreenDump.getOffset(400, 2, 1080)).toBe(140);
        expect(VgaTextScreenDump.getOffset(640, 1, 500)).toBe(-70);
    });
});
