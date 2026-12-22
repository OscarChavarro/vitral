// Port of java/base/src/test/vsdk/toolkit/io/image/VgaFontPersistenceTest.java
import { describe, expect, it } from "vitest";
import { IOException } from "java/io/IOException.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { VgaFontPersistence } from "vsdk/toolkit/io/image/VgaFontPersistence.js";
import { VgaFont } from "vsdk/toolkit/media/font/VgaFont.js";

const A = "A".charCodeAt(0);
const B = "B".charCodeAt(0);

/** A font of 256 glyphs of height rows, all empty but the row y of 'A', with its left and right pixels. */
function fontOf(height: number, y: number): Uint8Array {
    const rows = new Uint8Array(VgaFont.GLYPHS * height);
    rows[A * height + y] = 0x81;
    return rows;
}

/**
The fonts of the VGA in the raw format of its BIOS.
*/
describe("VgaFontPersistenceTest", () => {
    it("given_fontOf16Rows_when_read_then_itsGlyphs", () => {
        // Arrange
        const rows = fontOf(16, 5);

        // Action
        const font = VgaFontPersistence.importFont(FilePersistenceElement.ofBytes(rows), rows.length);

        // Assert
        expect(font.getGlyphHeight()).toBe(16);
        expect(font.getRow(A, 5)).toBe(0x81);
        expect(font.isSet(A, 0, 5)).toBe(true);
        expect(font.isSet(A, 7, 5)).toBe(true);
        expect(font.isSet(A, 1, 5)).toBe(false);
        expect(font.isSet(A, 0, 4)).toBe(false);
        expect(font.isSet(B, 0, 5)).toBe(false);
    });

    it("given_lengthThatIsNotAFont_when_read_then_fails", () => {
        // Arrange
        const rows = new Uint8Array(VgaFont.GLYPHS * 16 + 1);

        // Action and assert
        expect(() => VgaFontPersistence.importFont(FilePersistenceElement.ofBytes(rows), rows.length)).toThrow(
            IOException,
        );
        expect(() => VgaFontPersistence.importFont(FilePersistenceElement.ofBytes(new Uint8Array(0)), 0)).toThrow(
            IOException,
        );
    });
});
